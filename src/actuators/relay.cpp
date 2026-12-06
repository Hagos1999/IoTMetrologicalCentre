#include "relay.h"

namespace {
uint8_t pins_[Relay::MAX_CHANNELS];
bool    state_[Relay::MAX_CHANNELS];
uint8_t count_ = 0;
bool    activeLow_ = true;

void drive(uint8_t ch) {
  bool level = state_[ch] ? !activeLow_ : activeLow_;
  digitalWrite(pins_[ch], level ? HIGH : LOW);
}
}

namespace Relay {

void begin(const uint8_t* pins, uint8_t count, bool activeLow) {
  count_ = min(count, MAX_CHANNELS);
  activeLow_ = activeLow;
  for (uint8_t i = 0; i < count_; i++) {
    pins_[i] = pins[i];
    state_[i] = false;
    drive(i);                    // set OFF level first...
    pinMode(pins_[i], OUTPUT);   // ...then enable the output
    drive(i);
  }
}

void set(uint8_t channel, bool on) {
  if (channel >= count_ || state_[channel] == on) return;
  state_[channel] = on;
  drive(channel);
  Serial.printf("[RELAY] R%u -> %s\n", channel + 1, on ? "ON" : "OFF");
}

bool get(uint8_t channel) {
  return channel < count_ && state_[channel];
}

}  // namespace Relay
