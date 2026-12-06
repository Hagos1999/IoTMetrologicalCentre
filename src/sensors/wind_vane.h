#pragma once
#include <Arduino.h>

// RS485 Modbus-RTU wind vane SN-3000-FXJT-N01 (portable: any Stream, ESP8266 / ESP32).
// Datasheet: FC 0x03 only, reg 0x0000 = sector 0-7, reg 0x0001 = degrees 0-360 (45 deg steps).
struct WindVaneReading {
  bool        valid;
  uint8_t     sector;    // 0=N 1=NE 2=E 3=SE 4=S 5=SW 6=W 7=NW
  uint16_t    degrees;
  const char* label;     // "N", "NE", ...
  uint8_t     error;     // ModbusMaster result code (0 = OK)
};

namespace WindVane {
  // `bus` must already be opened at the sensor's baud (default 4800 8N1).
  void begin(Stream& bus, uint8_t address);
  WindVaneReading read();   // blocks up to ~2 s only if the sensor does not answer
}
