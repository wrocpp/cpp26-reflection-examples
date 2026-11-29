// A widget and the setters a small GUI library would have. Each setter is its own function in
// libwidget.a, so the linker keeps only the setters that kept code names.
// Included once per translation unit; no include guard, because the examples use no macros.
// Plain int and unsigned (32 bits on Cortex-M) keep the sample free of library headers, so a bare
// arm-none-eabi-g++ without a C++ library builds it.

namespace sample {

struct widget {
  int value;
  int min;
  int max;
  int width;
  int height;
  unsigned color;
  int rotation;
  bool hidden;
};

void set_value(widget& w, int value);
void set_range(widget& w, int min, int max);
void set_size(widget& w, int width, int height);
void set_color(widget& w, unsigned color);
void set_rotation(widget& w, int degrees);
void set_hidden(widget& w, bool hidden);

// One optional member of an options struct: the value and whether the caller wrote it.
template <class T>
struct maybe {
  T value{};
  bool written = false;
};

struct range {
  int min;
  int max;
};

struct extent {
  int width;
  int height;
};

// Every property of the widget as an optional member. Which members a caller wrote is known only
// at run time, so applying the struct names every setter.
struct options {
  maybe<int> value{};
  maybe<range> limits{};
  maybe<extent> size{};
  maybe<unsigned> color{};
  maybe<int> rotation{};
  maybe<bool> hidden{};
};

void apply(widget& w, const options& o);

}  // namespace sample
