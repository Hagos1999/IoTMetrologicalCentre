#include "wind_vane.h"
#include <ModbusMaster.h>

namespace {
ModbusMaster mb;
const uint16_t REG_SECTOR = 0x0000;   // reads sector + degrees in one request
const char* const LABELS[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
}

namespace WindVane {

void begin(Stream& bus, uint8_t address) {
  mb.begin(address, bus);
}

WindVaneReading read() {
  WindVaneReading r{false, 0, 0, "?", 0};
  r.error = mb.readHoldingRegisters(REG_SECTOR, 2);
  if (r.error != ModbusMaster::ku8MBSuccess) return r;
  uint16_t sector = mb.getResponseBuffer(0);
  uint16_t deg = mb.getResponseBuffer(1);
  if (sector > 7 || deg >= 360) return r;   // out of range -> don't trust it
  r.sector = sector;
  r.degrees = deg;
  r.label = LABELS[sector];
  r.valid = true;
  return r;
}

}  // namespace WindVane
