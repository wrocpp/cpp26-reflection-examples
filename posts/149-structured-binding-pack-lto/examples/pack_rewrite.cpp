// verify: gcc-only
// The call of pack_crash.cpp without a run-time structured binding pack, for a tuple-like type.
//
// Build: g++ -std=c++26 -O2 -flto pack_rewrite.cpp && ./a.out
// Prints "area: 76800" twice and exits 0, on GCC 16.2 and trunk with -flto.
//
// std::apply and an index sequence with std::get<I> give the members as a pack of function parameters,
// which the LTO writer streams. A pack in a consteval function never reaches the writer, so it may stay.

#include <cstddef>
#include <print>
#include <tuple>
#include <utility>

namespace {

constexpr int kWidth = 320;
constexpr int kHeight = 240;
constexpr int kDepth = 16;

// Calls f with every element of the tuple-like values, through an index sequence.
template <class T, class F>
auto call_with_elements(const T& values, F f) {
  return [&]<std::size_t... I>(std::index_sequence<I...>) {
    return f(std::get<I>(values)...);
  }(std::make_index_sequence<std::tuple_size_v<T>>{});
}

// A structured binding pack evaluated only at compile time: it builds with -flto.
template <class T>
consteval int sum_of_elements(const T& values) {
  const auto& [... element] = values;
  return (0 + ... + element);
}

}  // namespace

int main() {
  constexpr std::tuple screen{kWidth, kHeight, kDepth};
  static_assert(sum_of_elements(screen) == kWidth + kHeight + kDepth);

  const auto area = [](int width, int height, int) { return width * height; };
  std::println("area: {}", call_with_elements(screen, area));
  std::println("area: {}", std::apply(area, screen));
}
