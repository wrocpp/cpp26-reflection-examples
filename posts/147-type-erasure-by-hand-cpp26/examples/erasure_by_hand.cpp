// verify: gcc-only
// Sean Parent's runtime polymorphism, written by hand with C++26: a value type `drawable` holds any type with draw(),
// area() and scale(), copies like a value and needs no base class in the shapes. Inside, a private interface
// (concept_t) and a class template that implements it (model<T>); a 24-byte buffer keeps small shapes inline and
// larger ones go to the heap. One accessor written with deducing this (P0847) serves const and non-const callers and
// carries the constness of the drawable to the shape it holds.
// Build: g++ -std=c++26 -O1   (Compiler Explorer: g162, gsnapshot; clang2210 gives the same output)
// Prints the shapes, their total area, where each one is stored, sizeof(drawable) and the allocations of one copy of
// the row. The program has no macros and exits 0. With -Wall GCC 16.2 reports -Wmismatched-new-delete on the replaced
// operators, although the pair is matched, so the build above has no -Wall.
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <numbers>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace counters {
inline std::size_t allocations = 0;
}  // namespace counters

void* operator new(std::size_t size) {
  ++counters::allocations;
  if (void* p = std::malloc(size)) return p;
  throw std::bad_alloc{};
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

template <class T>
concept shape = requires(T& t, const T& ct, std::string& out, double factor) {
  ct.draw(out);
  { ct.area() } -> std::convertible_to<double>;
  t.scale(factor);
};

constexpr std::size_t kInlineBytes = 3 * sizeof(void*);  // room for a shape of three pointers' size

class drawable {
  // One accessor for const and non-const callers: a const drawable hands out a const concept_t. It comes first
  // because a function with a deduced return type must be defined before the members that call it.
  template <class Self>
  auto&& self(this Self&& me) {
    return std::forward_like<Self>(*me.object_);
  }

 public:
  template <class T>
    requires(!std::same_as<std::remove_cvref_t<T>, drawable> && shape<std::remove_cvref_t<T>>)
  drawable(T&& value) : object_{make<std::remove_cvref_t<T>>(std::forward<T>(value))} {}

  drawable(const drawable& other) : object_{other.object_->copy_into(buffer_.data())} {}
  drawable(drawable&& other) noexcept : object_{other.steal_into(buffer_)} {}
  drawable& operator=(drawable other) noexcept {
    destroy();
    object_ = other.steal_into(buffer_);
    return *this;
  }
  ~drawable() { destroy(); }

  void draw(std::string& out) const { self().draw(out); }
  double area() const { return self().area(); }
  void scale(double factor) { self().scale(factor); }
  bool stored_inline() const { return object_->is_inline(); }

 private:
  struct concept_t {
    virtual ~concept_t() = default;
    virtual void draw(std::string& out) const = 0;
    virtual double area() const = 0;
    virtual void scale(double factor) = 0;
    virtual concept_t* copy_into(std::byte* buffer) const = 0;
    virtual concept_t* move_into(std::byte* buffer) noexcept = 0;
    virtual bool is_inline() const = 0;
  };

  template <class T>
  static constexpr bool fits = sizeof(T) <= kInlineBytes && alignof(T) <= alignof(std::max_align_t) &&
                               std::is_nothrow_move_constructible_v<T>;

  template <class T>
  struct model final : concept_t {
    T value;

    explicit model(T v) : value{std::move(v)} {}
    void draw(std::string& out) const override { value.draw(out); }
    double area() const override { return value.area(); }
    void scale(double factor) override { value.scale(factor); }
    concept_t* copy_into(std::byte* buffer) const override { return make<T>(value, buffer); }
    concept_t* move_into(std::byte* buffer) noexcept override { return ::new (buffer) model{std::move(value)}; }
    bool is_inline() const override { return fits<model>; }
  };

  template <class T, class Arg>
  static concept_t* make(Arg&& value, std::byte* buffer) {
    if constexpr (fits<model<T>>) {
      return ::new (buffer) model<T>{T{std::forward<Arg>(value)}};
    } else {
      return new model<T>{T{std::forward<Arg>(value)}};
    }
  }
  template <class T, class Arg>
  concept_t* make(Arg&& value) {
    return make<T>(std::forward<Arg>(value), buffer_.data());
  }

  concept_t* steal_into(std::array<std::byte, kInlineBytes>& buffer) noexcept {
    if (!object_->is_inline()) return std::exchange(object_, nullptr);
    return object_->move_into(buffer.data());
  }
  void destroy() noexcept {
    if (object_ == nullptr) return;
    if (object_->is_inline()) {
      object_->~concept_t();
    } else {
      delete object_;
    }
  }

  alignas(std::max_align_t) std::array<std::byte, kInlineBytes> buffer_;
  concept_t* object_;
};

// ---- shapes: no base class, no virtual functions --------------------------------------------------------------
struct Circle {
  double radius;
  void draw(std::string& out) const { out += "circle "; }
  double area() const { return std::numbers::pi * radius * radius; }
  void scale(double factor) { radius *= factor; }
};

struct Square {
  double side;
  std::vector<double> history;  // makes Square too big for the buffer
  void draw(std::string& out) const { out += "square "; }
  double area() const { return side * side; }
  void scale(double factor) {
    history.push_back(side);
    side *= factor;
  }
};

constexpr double kRadius = 1;
constexpr double kSide = 2;
constexpr double kDouble = 2;

int main() {
  std::vector<drawable> row{Circle{.radius = kRadius}, Square{.side = kSide, .history = {kSide}},
                            Circle{.radius = kRadius}};
  row[1].scale(kDouble);

  counters::allocations = 0;
  const std::vector<drawable> copy = row;
  const std::size_t copy_allocations = counters::allocations;

  std::string out;
  double total = 0;
  for (const drawable& d : copy) {
    d.draw(out);
    total += d.area();
  }
  std::printf("%stotal area %.2f\n", out.c_str(), total);
  std::printf("inline: circle %d, square %d; sizeof(drawable) %zu\n", static_cast<int>(copy[0].stored_inline()),
              static_cast<int>(copy[1].stored_inline()), sizeof(drawable));
  std::printf("allocations to copy the row of three: %zu\n", copy_allocations);
}
