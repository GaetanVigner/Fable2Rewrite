// The host clock that --fable2_host_clock gives the game for its frame time (sub_82B69FA0), as a pure function so it
// can be tested out of the game (tests/host_clock_test.cpp).
//
// It keeps the game's value at its first read and adds the host's time since, never going back, and anchors again
// when the game's value falls more than a second behind (a reset of the game's clock).
//
// The render thread draws for that time less a delay, and reads the game's updates only up to it; the updates are
// stamped from the title's time base. If the first read comes early in loading, before the game's clock has its
// vblank base, the anchor stays seconds behind the time base for the whole run: the render thread then reads the
// updates seconds late, their ring fills, the game thread waits for room and play does not start (about 1 launch in
// 4). So the clock is also held to the time base: when it is more than kBehindTimeBase behind the time base's
// seconds ((its count - the title's origin) / the title's rate, the axis of the game's own clock and of the
// updates' stamps), it anchors again there, forward only. Before the title sets its origin and rate the time base
// is unknown (negative) and the clock is not held.
#pragma once

#include <algorithm>

namespace fable2 {

struct HostClockState {
  bool anchored = false;
  double game_at_anchor = 0.0;
  double host_at_anchor = 0.0;
  double last = 0.0;
};

enum class HostClockAnchor { kNone, kFirst, kGameBehind, kTimeBase };

constexpr double kBehindTimeBase = 0.1;

// game: the game's own value; host: the host's seconds now; time_base: the time base's seconds now, or a negative
// value when unknown; first_lag: test only, seconds the first anchor is put behind the game's value; hold: false
// gives the clock without the hold to the time base (the code before the fix, for the tests).
inline double HostClockRead(HostClockState& s, double game, double host, double time_base, double first_lag = 0.0,
                            bool hold = true, HostClockAnchor* anchor = nullptr) {
  HostClockAnchor why = HostClockAnchor::kNone;
  double value = s.game_at_anchor + (host - s.host_at_anchor);
  if (!s.anchored || game < value - 1.0) {
    const double lag = s.anchored ? 0.0 : first_lag;
    why = s.anchored ? HostClockAnchor::kGameBehind : HostClockAnchor::kFirst;
    s.anchored = true;
    s.game_at_anchor = game - lag;
    s.host_at_anchor = host;
    s.last = std::min(s.last, game - lag);
    value = game - lag;
  }
  if (hold && time_base >= 0.0 && value < time_base - kBehindTimeBase) {
    why = HostClockAnchor::kTimeBase;
    s.game_at_anchor = time_base;
    s.host_at_anchor = host;
    value = time_base;
  }
  if (value < s.last) value = s.last;
  s.last = value;
  if (anchor) *anchor = why;
  return value;
}

}  // namespace fable2
