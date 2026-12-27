#pragma once

// Battery conversion of the stock application (static analysis, 0x40285FAC),
// host-tested. Not compared with a multimeter.
#include <stdint.h>

namespace shbtn2_battery {

inline float volts(uint16_t raw) { return raw * 3.96f / 1024.0f; }

inline uint8_t percent(uint16_t raw) {
  const float v = volts(raw);
  if (v >= 4.2f) return 100;
  if (v <= 3.3f) return 0;
  const int p = static_cast<int>((v - 3.3f) * 100.0f / 0.9f);
  return static_cast<uint8_t>(p > 90 ? 100 : p);  // As stock.
}

}  // namespace shbtn2_battery
