// The firmware before the change: one value is set through the options struct.
#include "widget.hpp"

namespace {

constexpr int kValue = 60;
constexpr int kMax   = 240;

sample::widget dial{.value = 0, .min = 0, .max = kMax, .width = 0, .height = 0, .color = 0, .rotation = 0, .hidden = false};

// The options, constant, so they sit in flash and no code builds them.
constexpr sample::options kSetValue{.value = {.value = kValue, .written = true}};

}  // namespace

// A setter also reached through a pointer in .data, as an event table would hold it. The pointer
// has external linkage, so the compiler cannot assume it still holds set_hidden and calls through it.
constinit void (*on_idle)(sample::widget&, bool) = &sample::set_hidden;

int main() {
  sample::apply(dial, kSetValue);
  on_idle(dial, false);
  return dial.value == kValue ? 0 : 1;
}
