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
const int MAX_OWNERS = 5;
const char* owners[MAX_OWNERS];
int ownerCount = 0;
const char* owner = "";   // primary (owners[0])
SmsControl::Handler handler = nullptr;

bool inited = false, registered = false;   // no start-up SMS (saves credit)
bool callActive = false;
unsigned long callEndAt = 0;
unsigned long lastPoll = 0, lastStatus = 0, lastInitTry = 0;
String userLine;

// Compare the last 9 digits so "+255712..." matches "0712...".
bool sameNumber(const String& num, const char* allowed) {
  String a, b;
  for (char c : num) if (isDigit(c)) a += c;
  for (const char* p = allowed; *p; p++) if (isDigit(*p)) b += *p;
  if (a.length() < 9 || b.length() < 9) return false;
  return a.substring(a.length() - 9) == b.substring(b.length() - 9);
}

bool isOwner(const String& num) {
  for (int i = 0; i < ownerCount; i++)
    if (sameNumber(num, owners[i])) return true;
  return false;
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
  modem->sendAT(GF("+CNMI=2,1,0,1,0"));    // store new SMS on SIM (we poll it); push delivery reports
  modem->waitResponse();
  modem->sendAT(GF("+CSMP=49,167,0,0"));   // request a delivery report for every SMS we send
  modem->waitResponse();
  modem->sendAT(GF("+CMEE=2"));            // errors as text, e.g. "+CMS ERROR: ..."
  modem->waitResponse();
  // Show the SMS centre number (needed to SEND). Empty/wrong = sends fail.
  modem->sendAT(GF("+CSCA?"));
  String l;
  while (readLine(l, 2000)) {
    if (l.startsWith("+CSCA:")) Serial.printf("[SIM] SMS centre: %s\n", l.c_str());
    if (l == "OK" || l.indexOf("ERROR") >= 0) break;
  }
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

// Send an SMS and print every modem line, so a failure shows its real reason
// (e.g. "+CMS ERROR: ..."). Returns true on "+CMGS: <ref>".
bool sendSmsVerbose(const String& number, const String& text) {
  while (io->available()) io->read();
  io->print("AT+CMGS=\"");
  io->print(number);
  io->print("\"\r");
  // wait for the '>' prompt
  unsigned long t0 = millis();
  bool prompt = false;
  String early;
  while (millis() - t0 < 5000 && !prompt) {
    while (io->available()) {
      char c = io->read();
      if (c == '>') { prompt = true; break; }
      if (c != '\r' && c != '\n') early += c;
    }
    yield();
  }
  if (!prompt) {
    Serial.printf("[SMS] no '>' prompt from modem (got '%s')\n", early.c_str());
    io->write(0x1B);   // ESC: cancel
    return false;
  }
  io->print(text);
  io->write(0x1A);     // Ctrl+Z: send
  String l;
  t0 = millis();
  while (millis() - t0 < 60000) {   // network can take up to ~60 s
    if (!readLine(l, 1000)) continue;
    Serial.printf("[SMS]   modem: %s\n", l.c_str());
    if (l.startsWith("+CMGS:")) { readLine(l, 1000); return true; }
    if (l.indexOf("ERROR") >= 0) {
      if (l.indexOf("38") >= 0 || l.indexOf("network out of order") >= 0)
        Serial.println("[SMS]   hint: network rejected - often no airtime / SMS not allowed on this SIM");
      return false;
    }
  }
  Serial.println("[SMS]   timeout waiting for send result");
  return false;
}

void handleSms(const String& from, const String& text) {
  String cmd = text;
  cmd.trim();
  cmd.toUpperCase();
  Serial.printf("[SMS] from %s: \"%s\"\n", from.c_str(), cmd.c_str());
  if (!isOwner(from)) {
    Serial.println("[SMS] ignored: number not in allowed list");
    return;
  }
  String reply = handler ? handler(cmd) : String("No handler");
  Serial.printf("[SMS] reply: \"%s\"\n", reply.c_str());
  bool ok = sendSmsVerbose(from, reply);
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
    // Delivery report: +CDS: <fo>,<ref>,"<number>",<type>,"<sent>","<done>",<status>
    if (l.startsWith("+CDS:")) {
      int ref = -1;
      sscanf(l.c_str(), "+CDS: %*d,%d", &ref);
      int st = l.substring(l.lastIndexOf(',') + 1).toInt();
      const char* what = st == 0 ? "DELIVERED to phone" :
                         st < 32 ? "delivery confirmed (other)" :
                         st < 64 ? "PENDING - network still trying (phone off / no signal?)" :
                                   "FAILED - network gave up";
      Serial.printf("[SMS] delivery report for ref %d: status %d = %s\n", ref, st, what);
    }
    if (callActive && (l == "NO CARRIER" || l == "BUSY" || l == "NO ANSWER" || l == "NO DIALTONE")) {
      Serial.printf("[CALL] ended by network/phone: %s\r\n", l.c_str());
      callActive = false;
    }
    if (l == "RDY") { Serial.println("[SIM] !! modem rebooted (power?) - re-init"); inited = false; }
  }
}
}  // namespace

namespace SmsControl {

void begin(Stream& s, const char* const* numbers, int count, Handler h) {
  ownerCount = 0;
  for (int i = 0; i < count && ownerCount < MAX_OWNERS; i++)
    if (numbers[i] && numbers[i][0]) owners[ownerCount++] = numbers[i];
  owner = ownerCount ? owners[0] : "";
  Serial.printf("[SIM] %d allowed number(s); primary ends ...%s\n", ownerCount,
                strlen(owner) > 3 ? owner + strlen(owner) - 3 : owner);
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
  if (callActive && (long)(now - callEndAt) >= 0) {
    io->print("ATH\r\n");             // hang up
    Serial.println("[CALL] ring time over -> hang up (ATH)");
    callActive = false;
  }
  if (registered && !callActive && now - lastPoll >= POLL_MS) {
    lastPoll = now;
    pollInbox();
  }
}

bool send(const String& text) {
  if (!modem || !registered) return false;
  Serial.printf("[SMS] -> owner: \"%s\"\n", text.c_str());
  bool ok = sendSmsVerbose(owner, text);
  Serial.printf("[SMS] send %s\n", ok ? "OK" : "FAILED");
  return ok;
}

bool ready() { return registered; }

bool callOwner(unsigned long ringMs) {
  if (!modem || !registered || callActive) {
    Serial.println("[CALL] not placed: modem not registered or already calling");
    return false;
  }
  Serial.printf("[CALL] dialling primary owner for %lu s ...\r\n", ringMs / 1000);
  while (io->available()) io->read();
  io->print("ATD");
  io->print(owner);
  io->print(";\r\n");                 // ';' = voice call
  String l;
  unsigned long t0 = millis();
  while (millis() - t0 < 5000) {        // ATD replies OK quickly when the call starts
    if (!readLine(l, 1000)) continue;
    Serial.printf("[CALL]   modem: %s\r\n", l.c_str());
    if (l == "OK") { callActive = true; callEndAt = millis() + ringMs; return true; }
    if (l.indexOf("ERROR") >= 0 || l == "NO CARRIER" || l == "BUSY" || l == "NO DIALTONE") {
      Serial.println("[CALL] FAILED (calls barred on this SIM? no airtime?)");
      return false;
    }
  }
  Serial.println("[CALL] no reply to ATD - hanging up");
  io->print("ATH\r\n");
  return false;
}

bool calling() { return callActive; }

// ---- Phase 7d: GPRS (mobile data) ----
// Send a raw AT command and print every reply line for up to waitMs (stops early on
// a line containing `until`, if given, or on OK/ERROR when `until` is empty).
static void atShow(const char* cmd, unsigned long waitMs, const char* until = "") {
  while (io->available()) io->read();
  Serial.printf("[GPRS]   > %s\n", cmd);
  io->print(cmd);
  io->print("\r\n");
  String l;
  unsigned long t0 = millis();
  while (millis() - t0 < waitMs) {
    if (!readLine(l, 500)) continue;
    Serial.printf("[GPRS]   < %s\n", l.c_str());
    if (until[0] ? l.indexOf(until) >= 0 : (l == "OK" || l.indexOf("ERROR") >= 0)) break;
  }
}

// Explain why a TCP connect failed: data session state, DNS, and the data bearer.
static void gprsDiagnose(const char* host) {
  atShow("AT+CIPSTATUS", 3000, "STATE:");           // IP STATUS / PDP DEACT ...
  atShow("AT+CIFSR", 2000);                         // local IP (proves PDP context is up)
  String dns = String("AT+CDNSGIP=\"") + host + "\"";
  atShow(dns.c_str(), 15000, "+CDNSGIP:");          // 1,"host","ip" = DNS OK; 0,<err> = DNS failed
  atShow("AT+CGATT?", 2000);                        // 1 = attached to packet data
  Serial.println("[GPRS]   hints: DNS OK but TCP fails -> usually NO DATA BUNDLE (Airtel: *323# to check)");
  Serial.println("[GPRS]          +CDNSGIP: 0 -> DNS blocked/failed (also often no bundle)");
}
bool gprsUp() { return modem && modem->isGprsConnected(); }

bool httpGet(const char* apn, const char* user, const char* pass,
             const char* host, const String& path, int& code, String& body) {
  code = -1;
  body = "";
  if (!modem || !registered) { Serial.println("[GPRS] skipped: modem not registered"); return false; }
  if (callActive) { Serial.println("[GPRS] skipped: call in progress"); return false; }

  if (!modem->isGprsConnected()) {
    // A failed connect can block for minutes (TinyGSM waits up to 60-85 s per step),
    // so check the basics first and back off after a failure.
    static unsigned long lastFailAt = 0;
    const unsigned long FAIL_BACKOFF_MS = 10UL * 60 * 1000;
    if (lastFailAt && millis() - lastFailAt < FAIL_BACKOFF_MS) {
      Serial.printf("[GPRS] skipped: backing off after failed connect (%lu s left)\n",
                    (FAIL_BACKOFF_MS - (millis() - lastFailAt)) / 1000);
      return false;
    }
    int csq = modem->getSignalQuality();
    if (csq < 8 || csq == 99) {
      Serial.printf("[GPRS] skipped: signal too weak (CSQ %d, need >= 8)\n", csq);
      return false;
    }
    if (!modem->isNetworkConnected()) {
      Serial.println("[GPRS] skipped: not registered on network");
      return false;
    }
    Serial.printf("[GPRS] connecting, APN \"%s\", CSQ %d ...\n", apn, csq);
    unsigned long t0 = millis();
    if (!modem->gprsConnect(apn, user, pass)) {
      lastFailAt = millis();
      Serial.printf("[GPRS] connect FAILED after %lu s (no data bundle? wrong APN? weak signal?) - retry in 10 min\n",
                    (millis() - t0) / 1000);
      modem->gprsDisconnect();
      return false;
    }
    lastFailAt = 0;
    Serial.printf("[GPRS] connected in %lu s, IP %s\n", (millis() - t0) / 1000,
                  modem->localIP().toString().c_str());
  }

  TinyGsmClient client(*modem);
  unsigned long t0 = millis();
  if (!client.connect(host, 80)) {
    Serial.printf("[GPRS] TCP connect to %s FAILED after %lu ms - diagnosing:\n", host, millis() - t0);
    gprsDiagnose(host);
    modem->gprsDisconnect();
    return false;
  }
  client.print(String("GET ") + path + " HTTP/1.1\r\nHost: " + host +
               "\r\nConnection: close\r\n\r\n");

  // Read status line, skip headers, keep body.
  String line;
  bool inBody = false;
  while (millis() - t0 < 15000 && (client.connected() || client.available())) {
    while (client.available()) {
      char c = client.read();
      if (inBody) { if (body.length() < 64) body += c; continue; }
      if (c == '\r') continue;
      if (c == '\n') {
        if (code < 0 && line.startsWith("HTTP/")) code = line.substring(9, 12).toInt();
        if (line.length() == 0) inBody = true;   // blank line = end of headers
        line = "";
      } else if (line.length() < 120) {
        line += c;
      }
    }
    yield();
  }
  client.stop();
  body.trim();
  Serial.printf("[GPRS] HTTP %d in %lu ms\n", code, millis() - t0);
  return code == 200;
}

}  // namespace SmsControl
