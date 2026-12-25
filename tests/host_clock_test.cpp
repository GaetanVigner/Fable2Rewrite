// The host clock's cases (src/host_clock.h): the clock must follow the time base when the game's first read comes
// before its clock has a base, never go back, and keep the host's pace otherwise.
// Build and run: clang++ -std=c++20 -I src tests/host_clock_test.cpp -o host_clock_test && ./host_clock_test
// With --old, the clock without the hold to the time base: the first case must fail.
#include "host_clock.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace {

int g_failures = 0;
bool g_hold = true;

void Check(bool ok, const char* name, double got, double want) {
  std::printf("%s %s: got %.3f, want %.3f\n", ok ? "ok  " : "FAIL", name, got, want);
  if (!ok) ++g_failures;
}

bool Near(double a, double b, double tolerance = 0.11) { return std::fabs(a - b) <= tolerance; }

// The time base runs from t = 0 (seconds of the host); the game's own clock is the time base once it has its base,
// before that it runs at the same pace but early_offset seconds behind (no vblank base yet).
double Run(double base_at, double early_offset, double check_at, double second_base_at = -1.0,
           double second_base_jump = 0.0, double first_lag = 0.0, double game_ahead = 0.0) {
  fable2::HostClockState s;
  double value = 0.0, last = -1e9;
  for (double t = 0.0; t <= check_at + 1e-9; t += 0.004) {
    double game = t < base_at ? t + early_offset : t + game_ahead;
    if (second_base_at >= 0.0 && t >= second_base_at) game += second_base_jump;
    value = fable2::HostClockRead(s, game, t, t, first_lag, g_hold);
    if (value < last) {
      Check(false, "never goes back", value, last);
      return value;
    }
    last = value;
  }
  return value;
}

}  // namespace

int main(int argc, char** argv) {
  g_hold = !(argc > 1 && std::strcmp(argv[1], "--old") == 0);
  // First read before the base: the game's clock runs 4 s behind for its first 5 s, then its base is set.
  double v = Run(5.0, -4.0, 20.0);
  Check(Near(v, 20.0), "first read before the base, 15 s after the base is set", v, 20.0);
  // The base set late (8 s), 2 s behind before it.
  v = Run(8.0, -2.0, 30.0);
  Check(Near(v, 30.0), "base set late", v, 30.0);
  // The base set twice: a second base 0.5 s later than the time base at 12 s (the game's value moves back 0.5 s).
  v = Run(0.0, 0.0, 20.0, 12.0, -0.5);
  Check(Near(v, 20.0), "base set twice, the second behind", v, 20.0);
  // The game's value ahead of the time base by 4 s and by 0.5 s (presents counted faster than the vblank): the clock
  // keeps the host's pace from its anchor, it does not jump to the game's value.
  v = Run(0.0, 0.0, 20.0, -1.0, 0.0, 0.0, 4.0);
  Check(Near(v, 24.0), "the game 4 s ahead from its first read", v, 24.0);
  v = Run(0.0, 0.0, 20.0, -1.0, 0.0, 0.0, 0.5);
  Check(Near(v, 20.5), "the game 0.5 s ahead from its first read", v, 20.5);
  // The test switch: the first anchor 4 s behind; the clock must be back on the time base.
  v = Run(0.0, 0.0, 20.0, -1.0, 0.0, 4.0);
  Check(Near(v, 20.0), "first anchor 4 s behind (the test switch)", v, 20.0);
  // The title sets its origin and rate 3 s after the clock's first read: until then the time base is unknown
  // (negative) and the clock keeps the game's value; after, it is held to the time base.
  {
    fable2::HostClockState s;
    double v2 = 0.0;
    for (double t = 0.0; t <= 10.0 + 1e-9; t += 0.004) {
      const double game = t < 5.0 ? t - 4.0 : t;  // its base set at 5 s
      const double time_base = t < 3.0 ? -1.0 : t;
      v2 = fable2::HostClockRead(s, game, t, time_base, 0.0, g_hold);
      if (t < 3.0 - 1e-9 && !Near(v2, t - 4.0, 1e-6)) {
        Check(false, "before the origin and rate are set, the game's value at the host's pace", v2, t - 4.0);
        break;
      }
    }
    Check(Near(v2, 10.0), "origin and rate set after the first read", v2, 10.0);
  }
  // At the host's pace: 10 s of host time is 10 s of clock time once anchored.
  {
    fable2::HostClockState s;
    fable2::HostClockRead(s, 3.0, 100.0, 3.0, 0.0, g_hold);
    const double a = fable2::HostClockRead(s, 8.0, 105.0, 8.0, 0.0, g_hold);
    const double b = fable2::HostClockRead(s, 18.0, 115.0, 18.0, 0.0, g_hold);
    Check(Near(b - a, 10.0, 1e-9), "keeps the host's pace", b - a, 10.0);
  }
  std::printf("%d failure(s)%s\n", g_failures, g_hold ? "" : " (without the hold to the time base)");
  return g_failures == 0 ? 0 : 1;
}
