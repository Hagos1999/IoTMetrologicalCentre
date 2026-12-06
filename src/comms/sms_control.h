#pragma once
#include <Arduino.h>

// Phase 7b: SIM800L SMS command interface (TinyGSM; portable: any Stream, ESP8266 / ESP32).
// - Polls the SIM for unread SMS every POLL_MS, accepts only the owner's number,
//   passes the text to your handler and SMSes back the handler's reply.
// - Logs signal / network / supply voltage every STATUS_MS.
// - Lines typed in the Serial Monitor go straight to the modem (manual AT commands).
namespace SmsControl {
  using Handler = String (*)(const String& command);   // upper-cased, trimmed
  void begin(Stream& modemSerial, const char* ownerNumber, Handler handler);
  void update();                                        // call every loop()
  bool send(const String& text);                        // SMS to the owner
  bool ready();                                         // registered on network
}
