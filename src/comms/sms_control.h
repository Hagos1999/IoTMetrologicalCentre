#pragma once
#include <Arduino.h>

// Phase 7b: SIM800L SMS command interface (TinyGSM; portable: any Stream, ESP8266 / ESP32).
// - Polls the SIM for unread SMS every POLL_MS, accepts only the allowed numbers,
//   passes the text to your handler and SMSes back the handler's reply.
// - Logs signal / network / supply voltage every STATUS_MS.
// - Lines typed in the Serial Monitor go straight to the modem (manual AT commands).
namespace SmsControl {
  using Handler = String (*)(const String& command);   // upper-cased, trimmed
  // numbers[0] = primary owner (gets greeting/alerts); all of them may send commands.
  void begin(Stream& modemSerial, const char* const* numbers, int count, Handler handler);
  void update();                                        // call every loop()
  bool send(const String& text);                        // SMS to the primary owner
  bool ready();                                         // registered on network
  // Phase 7c: ring the primary owner for ringMs, then hang up (non-blocking).
  bool callOwner(unsigned long ringMs);
  bool calling();
  // Phase 7d: plain-HTTP GET over GPRS (opens the data session if needed; blocking,
  // up to ~60 s on first connect). Returns true on HTTP 200; code/body filled in.
  bool httpGet(const char* apn, const char* user, const char* pass,
               const char* host, const String& path, int& code, String& body);
  bool gprsUp();
}
