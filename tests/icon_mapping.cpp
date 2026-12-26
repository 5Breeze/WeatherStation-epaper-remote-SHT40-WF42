#include "../weather_icons.h"

// Compile-time regressions; no runtime or hardware dependency.
static_assert(weatherIcon(33) == 16, "sleet must use the snow glyph");
static_assert(weatherIcon(34) == 16, "snow mapping");
static_assert(weatherIcon(35) == 16, "snow mapping");
static_assert(weatherIcon(36) == 16, "server snow code must use snow, not wind");
static_assert(weatherIcon(37) == 16, "snow mapping");
static_assert(weatherIcon(38) == 16, "snow mapping");
static_assert(weatherIcon(39) == 16, "snow mapping");
static_assert(weatherIcon(40) == 16, "snow mapping");
static_assert(weatherIcon(25) == 13, "rain must use a precipitation glyph");
static_assert(weatherIcon(0) == 12, "clear weather regression");
static_assert(weatherIcon(2) == 58, "cloudy weather regression");
static_assert(weatherIcon(-1) != 16, "unknown weather must not show snow");
