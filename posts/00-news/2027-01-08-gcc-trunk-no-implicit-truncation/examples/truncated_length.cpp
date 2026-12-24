// verify: gcc-only
// Manual mint, not the pipeline: the warning needs GCC trunk (17 in development).
// Trunk:    g++ -std=c++26 truncated_length.cpp
// GCC 16.2: g++ -std=c++26 -Wconversion truncated_length.cpp
// Prints a cached length above INT_MAX and what an int out-parameter reports.
// The narrowing assignments are deliberate: they are what the compiler should flag.
// GCC 16.2 also warns that it ignores the attribute. Assumes a 64-bit long.
#include <cstdio>
#include <limits>
#include <optional>
#include <utility>

using cached_len [[gnu::no_implicit_truncation]] = long;

struct PlainEncoding { long len; };
struct MarkedEncoding { cached_len len; };

// The shape of the line in OpenSSL 4.1.0: a long assigned through an int*.
void plain_restore(int* len, const PlainEncoding& enc) { *len = enc.len; }
void marked_restore(int* len, const MarkedEncoding& enc) { *len = enc.len; }

// The same narrowing after a detour. On the trunk build of 2026-12-23 the
// attribute does not survive `auto` or template argument deduction.
void through_auto(int* len, const MarkedEncoding& enc) {
  auto copy = enc.len;
  *len = copy;
}

template <class T>
T pass_through(T value) { return value; }

void through_template(int* len, const MarkedEncoding& enc) { *len = pass_through(enc.len); }

// Refuses a length that int cannot hold, on any compiler with C++20.
std::optional<int> checked_restore(const MarkedEncoding& enc) {
  if (!std::in_range<int>(enc.len)) return std::nullopt;
  return static_cast<int>(enc.len);
}

constexpr long extra_bytes = 16;
constexpr long wraps_to_small = (1L << std::numeric_limits<unsigned>::digits) + extra_bytes;
static_assert(!std::in_range<int>(wraps_to_small), "needs a long wider than int");

int main() {
  const PlainEncoding plain{.len = wraps_to_small};
  const MarkedEncoding marked{.len = wraps_to_small};

  int from_plain{};
  int from_marked{};
  int from_auto{};
  int from_template{};
  plain_restore(&from_plain, plain);
  marked_restore(&from_marked, marked);
  through_auto(&from_auto, marked);
  through_template(&from_template, marked);

  std::printf("cached length:     %ld\n", wraps_to_small);
  std::printf("plain long field:  %d\n", from_plain);
  std::printf("marked field:      %d\n", from_marked);
  std::printf("through auto:      %d\n", from_auto);
  std::printf("through template:  %d\n", from_template);
  std::printf("checked:           %s\n", checked_restore(marked) ? "accepted" : "refused");
}
