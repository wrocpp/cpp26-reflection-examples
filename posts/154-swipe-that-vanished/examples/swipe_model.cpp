// verify: gcc-only
// A MODEL of a fault from the post "The swipe that vanished": not the library's code, no LVGL, no CppReflectUI.
// Build: g++ -std=c++26 swipe_model.cpp
// Prints: the round of a seeded random walk in which each version leaves the page away from 0, or that none does.
// Exits 0 when the broken version passes the hand-written turn-round at every moment, is caught by the walk, and the
// fixed version passes the same walk.
// Limits: one page, one property, integer steps. The round number belongs to this model, not to the library.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <optional>

namespace model {

constexpr int page_width      = 466;
constexpr int slide_steps     = 30;
constexpr int rounds          = 200;
constexpr int changes_a_round = 4;
constexpr int settle_slides   = 2;
constexpr int longest_wait    = slide_steps / 2;  // a change comes at most half a slide after the last

constexpr unsigned seed           = 12345;
constexpr unsigned lcg_multiplier = 1103515245;
constexpr unsigned lcg_increment  = 12345;
constexpr unsigned lcg_shift      = 16;

// The range of a slide: the page moves from `from` to `to`.
struct slide {
  int from;
  int to;
};
// Pages come in from the right and leave to the left, and the way back does the opposite.
constexpr slide asked[] = {
  {.from = page_width, .to = 0},   // comes in from the right
  {.from = -page_width, .to = 0},  // comes in from the left
  {.from = 0, .to = -page_width},  // leaves to the left
  {.from = 0, .to = page_width},   // leaves to the right
};
constexpr unsigned comings = 2;  // the first two of `asked`
constexpr slide from_the_right = asked[0];
constexpr slide from_the_left  = asked[1];
constexpr slide to_the_left    = asked[2];

constexpr bool within(int x, slide s) { return (x - s.from) * (x - s.to) <= 0; }

// The time of a slide is proportional to the distance left, rounded up to a whole step. A start outside the range
// has no time: 0.
constexpr int duration(int x, slide s) {
  if (!within(x, s)) return 0;
  const int range = std::abs(s.to - s.from);
  return (slide_steps * std::abs(s.to - x) + range - 1) / range;
}

enum class version { broken, fixed };

struct page {
  int begin;
  int end;
  int steps;
  int done;

  constexpr int x() const { return steps == 0 ? begin : begin + (end - begin) * done / steps; }
  constexpr void advance(int n) { done = std::min(done + n, steps); }

  // A page asked to slide while it stands at x(). The fixed version starts outside the range at the slide's own start.
  constexpr void ask(slide s, version v) {
    const int start = v == version::fixed && !within(x(), s) ? s.from : x();
    *this           = page{.begin = start, .end = s.to, .steps = duration(start, s), .done = 0};
  }
};

struct dice {
  unsigned state;
  constexpr unsigned next(unsigned bound) {
    state = state * lcg_multiplier + lcg_increment;
    return (state >> lcg_shift) % bound;
  }
};

struct finding {
  int round;
  int x;
};

// A page cut during a slide and asked back with the slide that turns it round, at every moment of the cut.
constexpr bool turns_round_at_every_moment(version v) {
  for (int cut = 1; cut < slide_steps; ++cut) {
    page p{.begin = 0, .end = 0, .steps = 0, .done = 0};
    p.ask(to_the_left, v);
    p.advance(cut);
    p.ask(from_the_left, v);
    p.advance(settle_slides * slide_steps);
    if (p.x() != 0) return false;
  }
  return true;
}

// Four requests at random moments of a slide, in any of the four slides, then one last request to come in and time to settle.
constexpr std::optional<finding> walk(version v) {
  dice d{.state = seed};
  page p{.begin = 0, .end = 0, .steps = 0, .done = 0};
  for (int round = 1; round <= rounds; ++round) {
    for (int change = 0; change < changes_a_round; ++change) {
      p.ask(asked[d.next(std::size(asked))], v);
      p.advance(static_cast<int>(d.next(longest_wait)) + 1);
    }
    p.ask(asked[d.next(comings)], v);
    p.advance(settle_slides * slide_steps);
    if (p.x() != 0) return finding{.round = round, .x = p.x()};
  }
  return std::nullopt;
}

void report(const char* name, std::optional<finding> f) {
  if (f) std::printf("%-6s page left at x=%d in round %d of %d\n", name, f->x, f->round, rounds);
  else std::printf("%-6s page at 0 after every one of %d rounds\n", name, rounds);
}

}  // namespace model

int main() {
  static_assert(model::turns_round_at_every_moment(model::version::broken));
  constexpr auto broken = model::walk(model::version::broken);
  constexpr auto fixed  = model::walk(model::version::fixed);
  model::report("broken", broken);
  model::report("fixed", fixed);
  return broken.has_value() && !fixed.has_value() ? 0 : 1;
}
