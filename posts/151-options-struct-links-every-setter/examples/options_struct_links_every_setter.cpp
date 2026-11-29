// verify: gcc-only
// An options struct applied at run time names every setter; a list of member names names only its own.
//
// Build: g++ -std=c++26 -Os options_struct_links_every_setter.cpp && ./a.out
// Prints six lines (value, then min and max, for each form) and exits 0.
//
// Assembly: arm-none-eabi-g++ -std=c++26 -mcpu=cortex-m4 -mthumb -Os -S
//   apply() calls all six setters, because which members were written is known only at run time.
//   by_struct() calls apply(), so a program that sets one member through the struct keeps all six.
//   by_name() calls set_value() and nothing else; by_names() calls set_min() and set_max().
// The setters are [[gnu::noipa]] so that they stay calls, as the functions of a library in another file do.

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
void apply(widget* w, const dial_options& o) {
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
constexpr int kMax = 240;
constexpr ui::widget kStructDial{.id = 1};
constexpr ui::widget kNamedDial{.id = 2};

}  // namespace

void by_struct(ui::widget* w, int v) { ui::apply(w, {.value = v}); }
void by_struct_range(ui::widget* w, int v) { ui::apply(w, {.min = 0, .max = v}); }
void by_name(ui::widget* w, int v) { ui::set<&ui::dial_options::value>(w, v); }
void by_names(ui::widget* w, int v) { ui::set<&ui::dial_options::min, &ui::dial_options::max>(w, 0, v); }

int main() {
  ui::widget struct_dial = kStructDial;
  ui::widget named_dial = kNamedDial;
  by_struct(&struct_dial, kValue);
  by_struct_range(&struct_dial, kMax);
  by_name(&named_dial, kValue);
  by_names(&named_dial, kMax);
}
