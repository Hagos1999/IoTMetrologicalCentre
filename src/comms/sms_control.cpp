#define TINY_GSM_MODEM_SIM800
#define TINY_GSM_RX_BUFFER 256
#include "sms_control.h"
#include <TinyGsmClient.h>
#include <StreamDebugger.h>

namespace {
// true = print every raw byte to/from the modem (very verbose; use when something is odd)
const bool RAW_AT_LOG = false;

const unsigned long POLL_MS = 5000;        // check SIM inbox
const unsigned long STATUS_MS = 60000;     // signal/network/voltage log (10 s until registered)
const unsigned long INIT_RETRY_MS = 10000;

StreamDebugger* dbg = nullptr;
TinyGsm* modem = nullptr;
Stream* io = nullptr;
const char* owner = "";
SmsControl::Handler handler = nullptr;

bool inited = false, registered = false, greeted = false;
unsigned long lastPoll = 0, lastStatus = 0, lastInitTry = 0;
String userLine;

// Compare the last 9 digits so "+255712..." matches "0712...".
bool isOwner(const String& num) {
  String a, b;
  for (char c : num) if (isDigit(c)) a += c;
  for (const char* p = owner; *p; p++) if (isDigit(*p)) b += *p;
  if (a.length() < 9 || b.length() < 9) return false;
  return a.substring(a.length() - 9) == b.substring(b.length() - 9);
}

// Read one line from the modem (blocking up to timeout). Returns false on timeout.
bool readLine(String& out, unsigned long timeoutMs) {
  out = "";
  unsigned long t0 = millis();
  while (millis() - t0 < timeoutMs) {
    while (io->available()) {
      char c = io->read();
      if (c == '\r') continue;
      if (c == '\n') { if (out.length()) return true; continue; }
      out += c;
    }
    yield();
  }
  return out.length() > 0;
}

// Send a bare "AT" and show exactly what comes back (bypasses TinyGSM).
void rawProbe() {
  while (io->available()) io->read();
  io->print("AT\r\n");
  String got;
  unsigned long t0 = millis();
  while (millis() - t0 < 1000) {
    while (io->available()) {
      char c = io->read();
      if (c == '\r') got += "\\r"; else if (c == '\n') got += "\\n";
      else if (c >= 32 && c < 127) got += c; else got += '?';
    }
    yield();
  }
  if (got.length()) Serial.printf("[SIM] raw probe: sent AT, got '%s'\n", got.c_str());
  else Serial.println("[SIM] raw probe: sent AT, got NOTHING (modem off / TXD-D4 / power)");
}

bool tryInit() {
  rawProbe();
  Serial.println("[SIM] init: AT / echo off / SMS text mode ...");
  if (!modem->init()) {
    Serial.println("[SIM] init FAILED: modem not answering (wiring / power / baud)");
    return false;
  }
  Serial.printf("[SIM] modem: %s\n", modem->getModemInfo().c_str());
  int sim = modem->getSimStatus();
  if (sim != 1) {   // 1 = SIM_READY
    Serial.printf("[SIM] SIM not ready (status %d): 0=error/missing, 2=PIN locked\n", sim);
    return false;
  }
  modem->sendAT(GF("+CMGF=1"));            // text mode
  if (modem->waitResponse() != 1) Serial.println("[SIM] AT+CMGF=1 failed");
  modem->sendAT(GF("+CSCS=\"GSM\""));      // plain character set
  modem->waitResponse();
  modem->sendAT(GF("+CNMI=2,1,0,0,0"));    // store new SMS on SIM (we poll it)
  modem->waitResponse();
  Serial.println("[SIM] init OK, SMS text mode");
  return true;
}

void logStatus() {
  int csq = modem->getSignalQuality();
  bool net = modem->isNetworkConnected();
  String op = modem->getOperator();
  uint16_t mv = modem->getBattVoltage();
  if (csq == 99 || csq <= 0) Serial.printf("[SIM] signal: none (CSQ %d)", csq);
  else Serial.printf("[SIM] signal: %d/31 = %d dBm", csq, -113 + 2 * csq);
  Serial.printf(" | network: %s %s | supply: %.2f V%s\n",
                net ? "REGISTERED" : "NOT registered", op.c_str(), mv / 1000.0f,
                mv && mv < 3500 ? " (LOW!)" : "");
  if (net && !registered) Serial.println("[SIM] network registered - SMS commands active");
  registered = net;
}

void handleSms(const String& from, const String& text) {
  String cmd = text;
  cmd.trim();
  cmd.toUpperCase();
  Serial.printf("[SMS] from %s: \"%s\"\n", from.c_str(), cmd.c_str());
  if (!isOwner(from)) {
    Serial.println("[SMS] ignored: not the owner's number");
    return;
  }
  String reply = handler ? handler(cmd) : String("No handler");
  Serial.printf("[SMS] reply: \"%s\"\n", reply.c_str());
  bool ok = modem->sendSMS(from, reply);
  Serial.printf("[SMS] reply send %s\n", ok ? "OK" : "FAILED");
}

void pollInbox() {
  modem->sendAT(GF("+CMGL=\"REC UNREAD\",0"));   // list unread, mark as read
  String line, from[4], text[4];
  int n = 0;
  bool inMsg = false;
  while (readLine(line, 5000)) {
    if (line == "OK" || line.indexOf("ERROR") >= 0) break;
    if (line.startsWith("+CMGL:")) {
      // +CMGL: 3,"REC UNREAD","+255712345678","","24/12/05,10:22:01+12"
      int q1 = line.indexOf("\",\"");
      int q2 = (q1 >= 0) ? line.indexOf('"', q1 + 3) : -1;
      if (n < 4 && q1 >= 0 && q2 > q1) {
        from[n] = line.substring(q1 + 3, q2);
        text[n] = "";
        inMsg = true;
        n++;
      } else {
        inMsg = false;
      }
    } else if (inMsg) {
      if (text[n - 1].length()) text[n - 1] += ' ';
      text[n - 1] += line;
    }
  }
  if (n == 0) return;
  modem->sendAT(GF("+CMGDA=\"DEL READ\""));   // keep the SIM inbox empty
  modem->waitResponse(5000);
  for (int i = 0; i < n; i++) handleSms(from[i], text[i]);
}

void pollUser() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      userLine.trim();
      if (userLine.length()) {
        Serial.printf("[SIM] > %s\n", userLine.c_str());
        io->print(userLine);
        io->print("\r\n");
        String l;
        while (readLine(l, 2000)) {
          Serial.printf("[SIM] < %s\n", l.c_str());
          if (l == "OK" || l.indexOf("ERROR") >= 0) break;
        }
      }
      userLine = "";
    } else if (userLine.length() < 200) {
      userLine += c;
    }
  }
}

// Print anything the modem says on its own (RDY, UNDER-VOLTAGE, +CMTI, ...).
void drainUnsolicited() {
  String l;
  while (io->available() && readLine(l, 50)) {
    Serial.printf("[SIM] < %s\n", l.c_str());
    if (l.indexOf("UNDER-VOLTAGE") >= 0) Serial.println("[SIM] !! supply sagging");
    if (l == "RDY") { Serial.println("[SIM] !! modem rebooted (power?) - re-init"); inited = false; }
  }
}
}  // namespace

namespace SmsControl {

void begin(Stream& s, const char* ownerNumber, Handler h) {
  owner = ownerNumber;
  handler = h;
  if (RAW_AT_LOG) { dbg = new StreamDebugger(s, Serial); io = dbg; }
  else io = &s;
  modem = new TinyGsm(*io);
  Serial.println("[SIM] SMS control: type AT... + Enter to talk to the modem directly");
  lastInitTry = millis() - INIT_RETRY_MS + 3000;   // first init ~3 s after boot
}

void update() {
  if (!modem) return;
  pollUser();
  unsigned long now = millis();

  if (!inited) {
    if (now - lastInitTry >= INIT_RETRY_MS) {
      lastInitTry = now;
      inited = tryInit();
      if (inited) { logStatus(); lastStatus = millis(); }
    }
    return;
  }

  drainUnsolicited();

  if (now - lastStatus >= (registered ? STATUS_MS : 10000UL)) {   // fast until registered
    lastStatus = now;
    logStatus();
  }
  if (registered && !greeted) {
    greeted = true;
    send("Weather station online. Send HELP for commands.");
  }
  if (registered && now - lastPoll >= POLL_MS) {
    lastPoll = now;
    pollInbox();
  }
}

bool send(const String& text) {
  if (!modem || !registered) return false;
  Serial.printf("[SMS] -> owner: \"%s\"\n", text.c_str());
  bool ok = modem->sendSMS(owner, text);
  Serial.printf("[SMS] send %s\n", ok ? "OK" : "FAILED");
  return ok;
}

bool ready() { return registered; }

}  // namespace SmsControl
