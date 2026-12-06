#pragma once
#include <Arduino.h>

// RS485 Modbus-RTU cup anemometer SN-3000-FSJT-N01 (portable: any Stream, ESP8266 / ESP32).
// Datasheet: FC 0x03, reg 0x0000 = wind speed x10 (0.1 m/s), range 0-70 m/s.
struct AnemometerReading {
  bool     valid;
  float    speedMs;   // m/s
  uint16_t raw;       // register value (speed x10)
  uint8_t  error;     // ModbusMaster result code (0 = OK)
};

namespace Anemometer {
  // `bus` must already be opened at the sensor's baud (default 4800 8N1).
  void begin(Stream& bus, uint8_t address);
  AnemometerReading read();   // blocks up to ~2 s only if the sensor does not answer
  // One-time setup: writes reg 0x07D0 (device address, FC 06) on the CURRENT address.
  // Only the anemometer may be on the bus. Returns the ModbusMaster result code.
  uint8_t setAddress(uint8_t newAddress);
  const char* errorName(uint8_t code);
}
