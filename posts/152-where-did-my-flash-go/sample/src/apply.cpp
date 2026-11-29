// libwidget.a: the function that applies an options struct. It is a separate translation unit, so
// the setters stay calls (as they would to a C library) instead of being inlined.
#include "widget.hpp"

namespace sample {

void apply(widget& w, const options& o) {
  if (o.limits.written) set_range(w, o.limits.value.min, o.limits.value.max);
  if (o.value.written) set_value(w, o.value.value);
  if (o.size.written) set_size(w, o.size.value.width, o.size.value.height);
  if (o.color.written) set_color(w, o.color.value);
  if (o.rotation.written) set_rotation(w, o.rotation.value);
  if (o.hidden.written) set_hidden(w, o.hidden.value);
}

}  // namespace sample
