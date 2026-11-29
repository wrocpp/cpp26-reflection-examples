// verify: gcc-only
// struct_only.cpp with apply() marked [[gnu::always_inline]]: the branches fold, and a link keeps one setter at -Os.
//
// Build: g++ -std=c++26 -Os struct_only_inlined.cpp && ./a.out
// Prints "dial 1: value 60" and exits 0.
//
// Link for the Cortex-M4 as in struct_only.cpp. At -Os, nm lists set_value() and no other setter.
// The library part is the same as in options_struct_links_every_setter.cpp, except for the attribute on apply().

#include <concepts>
#include <cstdio>
#include <optional>

namespace ui {

struct widget {
  int id;
};

[[gnu::noipa]] void set_value(widget* w, int v) { std::printf("dial %d: value %d\n", w->id, v); }
[[gnu::noipa]] void set_min(widget* w, int v) { std::printf("dial %d: min %d\n", w->id, v); }
[[gnu::noipa]] void set_max(widget* w, int v) { std::printf("dial %d: max %d\n", w->id, v); }
[[gnu::noipa]] void set_width(widget* w, int v) { std::printf("dial %d: width %d\n", w->id, v); }
[[gnu::noipa]] void set_height(widget* w, int v) { std::printf("dial %d: height %d\n", w->id, v); }
[[gnu::noipa]] void set_rotation(widget* w, int v) { std::printf("dial %d: rotation %d\n", w->id, v); }

// One optional property. Its type carries the setter that applies it.
template <auto Setter>
struct option {
  std::optional<int> given;

  constexpr option() = default;
  constexpr option(int v) : given{v} {}  // implicit, so that {.value = 60} works
};

struct dial_options {
  option<set_value> value{};
  option<set_min> min{};
  option<set_max> max{};
  option<set_width> width{};
  option<set_height> height{};
  option<set_rotation> rotation{};
};

template <auto Setter>
void apply_one(widget* w, const option<Setter>& o) {
  if (o.given) Setter(w, *o.given);
}

// The run-time form. Every member has a branch, and every branch names its setter.
[[gnu::always_inline]] inline void apply(widget* w, const dial_options& o) {
  apply_one(w, o.value);
  apply_one(w, o.min);
  apply_one(w, o.max);
  apply_one(w, o.width);
  apply_one(w, o.height);
  apply_one(w, o.rotation);
}

template <class Member>
struct setter_of;

template <class Class, auto Setter>
struct setter_of<option<Setter> Class::*> {
  static constexpr auto function = Setter;
};

// The compile-time form. The members are template arguments, so only their setters are named.
template <auto... Members>
void set(widget* w, std::same_as<int> auto... values)
  requires(sizeof...(Members) == sizeof...(values))
{
  (setter_of<decltype(Members)>::function(w, values), ...);
}

}  // namespace ui

namespace {

constexpr int kValue = 60;
constexpr ui::widget kStructDial{.id = 1};

}  // namespace

void by_struct(ui::widget* w, int v) { ui::apply(w, {.value = v}); }

int main() {
  ui::widget dial = kStructDial;
  by_struct(&dial, kValue);
}
