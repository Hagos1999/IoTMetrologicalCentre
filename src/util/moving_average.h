#pragma once
#include <Arduino.h>
#include <math.h>

// Simple moving average over the last N valid samples (portable: ESP8266 / ESP32).
// Invalid samples (NAN) are never added, so a failed read doesn't pull the average.
template <uint8_t N>
class MovingAverage {
 public:
  float add(float v) {
    if (isnan(v)) return value();
    if (count_ == N) sum_ -= buf_[idx_]; else count_++;
    buf_[idx_] = v;
    sum_ += v;
    idx_ = (idx_ + 1) % N;
    return value();
  }
  float value() const { return count_ ? sum_ / count_ : NAN; }
  uint8_t count() const { return count_; }
  void reset() { count_ = 0; idx_ = 0; sum_ = 0; }

 private:
  float buf_[N] = {};
  float sum_ = 0;
  uint8_t idx_ = 0, count_ = 0;
};

// Average of directions in degrees (0-359), done with unit vectors so that
// 350 and 10 average to 0, not 180.
template <uint8_t N>
class DirectionAverage {
 public:
  float add(float deg) {
    if (isnan(deg)) return value();
    float r = deg * DEG_TO_RAD;
    s_.add(sinf(r));
    c_.add(cosf(r));
    return value();
  }
  float value() const {
    if (!s_.count()) return NAN;
    float d = atan2f(s_.value(), c_.value()) * RAD_TO_DEG;
    return d < 0 ? d + 360.0f : d;
  }

 private:
  MovingAverage<N> s_, c_;
};
