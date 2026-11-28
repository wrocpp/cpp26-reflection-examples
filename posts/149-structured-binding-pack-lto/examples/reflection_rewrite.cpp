// verify: gcc-only
// The call of pack_crash.cpp without a run-time structured binding pack, for a plain aggregate.
//
// Build: g++ -std=c++26 -freflection -O2 -flto reflection_rewrite.cpp && ./a.out
// Prints "area: 76800" and exits 0, on GCC 16.2 and trunk with -flto.
//
// Reflection lists the members, and an index sequence turns the list into a pack of function arguments.
// A template for loop visits members one at a time, but a single call with all of them needs a pack.

#include <cstddef>
#include <meta>
#include <print>
#include <utility>

namespace {

constexpr int kWidth = 320;
constexpr int kHeight = 240;
constexpr int kDepth = 16;

struct Screen {
  int width;
  int height;
  int depth;
};

// The non-static data members of T, in declaration order.
template <class T>
constexpr auto members_of_type =
    std::define_static_array(std::meta::nonstatic_data_members_of(^^T, std::meta::access_context::unchecked()));

// Calls f with every member of the aggregate values: what "const auto& [... member] = values;" gives.
template <class T, class F>
auto call_with_members(const T& values, F f) {
  return [&]<std::size_t... I>(std::index_sequence<I...>) {
    return f(values.[:members_of_type<T>[I]:]...);
  }(std::make_index_sequence<members_of_type<T>.size()>{});
}

}  // namespace

int main() {
  constexpr Screen screen{.width = kWidth, .height = kHeight, .depth = kDepth};
  const int area = call_with_members(screen, [](int width, int height, int) { return width * height; });
  std::println("area: {}", area);
}
