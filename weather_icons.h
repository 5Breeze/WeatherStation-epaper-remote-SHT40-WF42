#pragma once
#include <stdint.h>

inline constexpr uint8_t weatherIcon(int index) {
  if (index == 0) return 12;
  if (index >= 1 && index <= 3) return 58;
  if (index == 4) return 54;
  if (index >= 5 && index <= 18) return 34;
  if (index >= 19 && index <= 32) return 13;
  if (index >= 33 && index <= 40) return 16;
  if (index >= 41 && index <= 43) return 37;
  return 26;
}
