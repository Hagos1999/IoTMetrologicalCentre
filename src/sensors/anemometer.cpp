#include "anemometer.h"
#include <ModbusMaster.h>

namespace {
ModbusMaster mb;
const uint16_t REG_WIND_SPEED = 0x0000;
const uint16_t REG_DEVICE_ADDR = 0x07D0;
const float    MAX_SPEED_MS = 70.0f;   // datasheet range
}

namespace Anemometer {

void begin(Stream& bus, uint8_t address) {
  mb.begin(address, bus);
}

AnemometerReading read() {
  AnemometerReading r{false, NAN, 0, 0};
  r.error = mb.readHoldingRegisters(REG_WIND_SPEED, 1);
  if (r.error != ModbusMaster::ku8MBSuccess) return r;
  r.raw = mb.getResponseBuffer(0);
  float v = r.raw / 10.0f;
  if (v > MAX_SPEED_MS) return r;   // out of range -> garbage, don't trust it
  r.speedMs = v;
  r.valid = true;
  return r;
}

uint8_t setAddress(uint8_t newAddress) {
  return mb.writeSingleRegister(REG_DEVICE_ADDR, newAddress);
}

const char* errorName(uint8_t code) {
  switch (code) {
    case ModbusMaster::ku8MBSuccess: return "OK";
    case ModbusMaster::ku8MBResponseTimedOut: return "timeout";
    case ModbusMaster::ku8MBInvalidCRC: return "bad CRC";
    case ModbusMaster::ku8MBInvalidSlaveID: return "wrong slave ID";
    case ModbusMaster::ku8MBInvalidFunction: return "wrong function";
    case ModbusMaster::ku8MBIllegalFunction: return "exception: illegal function";
    case ModbusMaster::ku8MBIllegalDataAddress: return "exception: illegal address";
    case ModbusMaster::ku8MBIllegalDataValue: return "exception: illegal value";
    case ModbusMaster::ku8MBSlaveDeviceFailure: return "exception: device failure";
    default: return "unknown";
  }
}

}  // namespace Anemometer
