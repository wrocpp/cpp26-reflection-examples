// verify: gcc-only
// A C++26 structured binding pack in a function template. GCC bug 123970.
//
// Build: g++ -std=c++26 -O2 pack_crash.cpp && ./a.out
// Prints "area: 76800" and exits 0.
//
// Add -flto and GCC 16.1, 16.2 and trunk (17.0.0 20261128) stop while they write the LTO object:
//   internal compiler error: tree code 'decltype_type' is not supported in LTO streams
// pack_rewrite.cpp and reflection_rewrite.cpp do the same call without the pack and build with -flto.

#include <print>

namespace {

constexpr int kWidth = 320;
constexpr int kHeight = 240;
constexpr int kDepth = 16;

struct Screen {
  int width;
  int height;
  int depth;
};

// Calls f with every member of values. The pack variable keeps a front-end type that the LTO writer cannot stream.
template <class T, class F>
auto call_with_members(const T& values, F f) {
  const auto& [... member] = values;
  return f(member...);
}

}  // namespace

int main() {
  constexpr Screen screen{.width = kWidth, .height = kHeight, .depth = kDepth};
  const int area = call_with_members(screen, [](int width, int height, int) { return width * height; });
  std::println("area: {}", area);
}
