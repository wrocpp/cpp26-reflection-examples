// libwidget.a: the setters. Each is its own function, so the linker can drop each one.
#include "widget.hpp"

namespace sample {

namespace {

constexpr int kFullTurn = 360;
constexpr unsigned kOpaque = 0xFF000000u;

int clamp(int value, int low, int high) {
  return value < low ? low : value > high ? high : value;
}

}  // namespace

void set_value(widget& w, int value) { w.value = clamp(value, w.min, w.max); }

void set_range(widget& w, int min, int max) {
  w.min   = min < max ? min : max;
  w.max   = min < max ? max : min;
  w.value = clamp(w.value, w.min, w.max);
}

void set_size(widget& w, int width, int height) {
  w.width  = width < 0 ? 0 : width;
  w.height = height < 0 ? 0 : height;
}

void set_color(widget& w, unsigned color) { w.color = color | kOpaque; }

void set_rotation(widget& w, int degrees) {
  const int turned = degrees % kFullTurn;
  w.rotation       = turned < 0 ? turned + kFullTurn : turned;
}

void set_hidden(widget& w, bool hidden) { w.hidden = hidden; }

}  // namespace sample
