// verify: gcc-only
// What each pimpl costs for one Impl (an int and two std::string): the object's size and the heap allocations to
// construct one and to copy one. Five designs: unique_ptr, std::indirect, the inline buffer of size_in_header.cpp,
// no pimpl at all, and an Impl that std::meta::define_aggregate builds in the header from a member list.
// Allocations are counted by a replaced operator new; the name is long enough to leave the string's small buffer, so
// each string costs one allocation.
// Build: g++ -std=c++26 -freflection -O1   (Compiler Explorer: g162 and gsnapshot)
// Sizes are libstdc++ 16.2's layout. With -Wall GCC 16.2 reports -Wmismatched-new-delete on the replaced operators,
// although the pair is matched, so the build above has no -Wall. The program has no macros and exits 0.
#include <meta>

#include <array>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <new>
#include <string>
#include <string_view>
#include <utility>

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
void keep(T& value) {  // stops the optimiser from removing an object it can see is unused
  asm volatile("" : : "r"(&value) : "memory");
}

struct Impl {
  int id;
  std::string name;
  std::string label;
};

// The inline buffer of size_in_header.cpp, reduced to what this program needs.
template <class T, std::size_t Size, std::size_t Align>
class inline_pimpl {
 public:
  template <class... Args>
  explicit inline_pimpl(Args&&... args) {
    static_assert(sizeof(T) == Size && alignof(T) == Align);
    ::new (static_cast<void*>(storage_.data())) T{std::forward<Args>(args)...};
  }
  inline_pimpl(const inline_pimpl& other) { ::new (static_cast<void*>(storage_.data())) T{*other.get()}; }
  inline_pimpl& operator=(const inline_pimpl&) = delete;
  ~inline_pimpl() { get()->~T(); }

  const T* get() const noexcept { return std::launder(reinterpret_cast<const T*>(storage_.data())); }
  T* get() noexcept { return std::launder(reinterpret_cast<T*>(storage_.data())); }

 private:
  alignas(Align) std::array<std::byte, Size> storage_;
};

constexpr std::size_t kImplSize = 72;  // libstdc++ 16.2: an int and two strings
constexpr std::size_t kImplAlign = 8;

struct WidgetUnique {
  std::unique_ptr<Impl> impl;
  WidgetUnique(int id, std::string_view name)
      : impl{std::make_unique<Impl>(Impl{.id = id, .name = std::string{name}, .label = std::string{name}})} {}
  WidgetUnique(const WidgetUnique& other) : impl{std::make_unique<Impl>(*other.impl)} {}
};

struct WidgetIndirect {
  std::indirect<Impl> impl;
  WidgetIndirect(int id, std::string_view name)
      : impl{Impl{.id = id, .name = std::string{name}, .label = std::string{name}}} {}
};

struct WidgetBuffer {
  inline_pimpl<Impl, kImplSize, kImplAlign> impl;
  WidgetBuffer(int id, std::string_view name) : impl{id, std::string{name}, std::string{name}} {}
};

struct WidgetPlain {
  Impl impl;
  WidgetPlain(int id, std::string_view name) : impl{.id = id, .name = std::string{name}, .label = std::string{name}} {}
};

struct GeneratedImpl;
consteval {
  std::meta::define_aggregate(^^GeneratedImpl, {
                                                   std::meta::data_member_spec(^^int, {.name = "id"}),
                                                   std::meta::data_member_spec(^^std::string, {.name = "name"}),
                                                   std::meta::data_member_spec(^^std::string, {.name = "label"}),
                                               });
}

struct WidgetGenerated {
  GeneratedImpl impl;
  WidgetGenerated(int id, std::string_view name)
      : impl{.id = id, .name = std::string{name}, .label = std::string{name}} {}
};

constexpr int kWidgetId = 1;
constexpr std::string_view kLongName = "a name long enough to leave the small string buffer of the library";

struct cost {
  std::size_t size;
  std::size_t construct;
  std::size_t copy;
};

template <class Widget>
cost measure() {
  counters::allocations = 0;
  {
    Widget widget{kWidgetId, kLongName};
    keep(widget);
  }
  const std::size_t construct = counters::allocations;
  Widget original{kWidgetId, kLongName};
  counters::allocations = 0;
  {
    Widget copy{original};
    keep(copy);
  }
  return {.size = sizeof(Widget), .construct = construct, .copy = counters::allocations};
}

void report(std::string_view design, cost c) {
  std::printf("%-34.*s sizeof %3zu  allocations: construct %zu, copy %zu\n", static_cast<int>(design.size()),
              design.data(), c.size, c.construct, c.copy);
}

int main() {
  report("unique_ptr<Impl>", measure<WidgetUnique>());
  report("std::indirect<Impl>", measure<WidgetIndirect>());
  report("inline buffer, size in header", measure<WidgetBuffer>());
  report("Impl as a member (no pimpl)", measure<WidgetPlain>());
  report("Impl from define_aggregate", measure<WidgetGenerated>());
}
