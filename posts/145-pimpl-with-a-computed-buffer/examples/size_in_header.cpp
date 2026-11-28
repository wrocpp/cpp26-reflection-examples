// verify: gcc-only
// A pimpl that keeps its Impl inside the object, in a buffer whose size is a number written in the header. The .cpp,
// where Impl is complete, checks the number with static_assert, and the C++26 message (P2741) carries the right value,
// so a wrong number fails the build with "set Widget::kImplSize to 72".
// One file plays both roles: the part marked "widget.hpp" sees only the incomplete Impl, the part marked "widget.cpp"
// defines it.
// Build: g++ -std=c++26 -O1   (Compiler Explorer: g162; clang2210 gives the same output)
// Prints: "7:gizmo:w-gizmo sizeof(Widget)=72 sizeof(Impl)=72 alignof(Impl)=8" (libstdc++ 16.2 layout: an int and two
// std::string). The program has no macros and exits 0. The failing build is quoted in the README.
#include <array>
#include <cstddef>
#include <cstdio>
#include <new>
#include <string>
#include <string_view>
#include <utility>

// ---- widget.hpp: Impl is incomplete here ----------------------------------------------------------------------
template <class T, std::size_t Size, std::size_t Align>
class inline_pimpl {
 public:
  template <class... Args>
  explicit inline_pimpl(Args&&... args);  // defined where T is complete
  inline_pimpl(const inline_pimpl& other);
  inline_pimpl(inline_pimpl&& other) noexcept;
  inline_pimpl& operator=(const inline_pimpl& other);
  inline_pimpl& operator=(inline_pimpl&& other) noexcept;
  ~inline_pimpl();

  T* operator->() noexcept { return std::launder(reinterpret_cast<T*>(storage_.data())); }
  const T* operator->() const noexcept { return std::launder(reinterpret_cast<const T*>(storage_.data())); }

 private:
  alignas(Align) std::array<std::byte, Size> storage_;
};

class Widget {
 public:
  struct Impl;
  static constexpr std::size_t kImplSize = 72;  // the number to keep in step with Impl
  static constexpr std::size_t kImplAlign = 8;

  Widget(int id, std::string name);
  std::string describe() const;

 private:
  inline_pimpl<Impl, kImplSize, kImplAlign> impl_;
};

// ---- widget.cpp: Impl is complete here ------------------------------------------------------------------------
struct Widget::Impl {
  int id;
  std::string name;
  std::string label;
};

// A static_assert message built at compile time (P2741): any object with constant data() and size() will do.
constexpr std::size_t kMessageCapacity = 96;
constexpr std::size_t kDecimalBase = 10;

struct message {
  std::array<char, kMessageCapacity> chars{};
  std::size_t length = 0;

  constexpr const char* data() const { return chars.data(); }
  constexpr std::size_t size() const { return length; }  // exact, or clang prints the unused tail as NULs

  constexpr message& operator<<(std::string_view text) {
    for (char c : text) chars[length++] = c;
    return *this;
  }
  constexpr message& operator<<(std::size_t value) {
    std::array<char, kDecimalBase * 2> reversed{};
    std::size_t count = 0;
    do {
      reversed[count++] = static_cast<char>('0' + value % kDecimalBase);
      value /= kDecimalBase;
    } while (value != 0);
    while (count != 0) chars[length++] = reversed[--count];
    return *this;
  }
};

consteval message layout_message(std::string_view constant, std::size_t actual) {
  message out{};
  out << "set Widget::" << constant << " to " << actual;
  return out;
}

static_assert(sizeof(Widget::Impl) == Widget::kImplSize, layout_message("kImplSize", sizeof(Widget::Impl)));
static_assert(alignof(Widget::Impl) == Widget::kImplAlign, layout_message("kImplAlign", alignof(Widget::Impl)));

template <class T, std::size_t S, std::size_t A>
template <class... Args>
inline_pimpl<T, S, A>::inline_pimpl(Args&&... args) {
  ::new (static_cast<void*>(storage_.data())) T{std::forward<Args>(args)...};
}
template <class T, std::size_t S, std::size_t A>
inline_pimpl<T, S, A>::inline_pimpl(const inline_pimpl& other) {
  ::new (static_cast<void*>(storage_.data())) T{*other.operator->()};
}
template <class T, std::size_t S, std::size_t A>
inline_pimpl<T, S, A>::inline_pimpl(inline_pimpl&& other) noexcept {
  ::new (static_cast<void*>(storage_.data())) T{std::move(*other.operator->())};
}
template <class T, std::size_t S, std::size_t A>
auto inline_pimpl<T, S, A>::operator=(const inline_pimpl& other) -> inline_pimpl& {
  *operator->() = *other.operator->();
  return *this;
}
template <class T, std::size_t S, std::size_t A>
auto inline_pimpl<T, S, A>::operator=(inline_pimpl&& other) noexcept -> inline_pimpl& {
  *operator->() = std::move(*other.operator->());
  return *this;
}
template <class T, std::size_t S, std::size_t A>
inline_pimpl<T, S, A>::~inline_pimpl() {
  operator->()->~T();
}

// The label is built before the call, so moving name into Impl afterwards is safe.
Widget::Widget(int id, std::string name) : impl_{id, std::move(name), "w-" + name} {}

std::string Widget::describe() const { return std::to_string(impl_->id) + ":" + impl_->name + ":" + impl_->label; }

// ---- main.cpp ---------------------------------------------------------------------------------------------------
constexpr int kWidgetId = 7;

int main() {
  const Widget original{kWidgetId, "gizmo"};
  const Widget copy = original;
  std::printf("%s sizeof(Widget)=%zu sizeof(Impl)=%zu alignof(Impl)=%zu\n", copy.describe().c_str(), sizeof(Widget),
              sizeof(Widget::Impl), alignof(Widget::Impl));
}
