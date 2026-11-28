// verify: gcc-only
// A slot for one object of a KNOWN type T, built from a union, as C++23 compilers accept it: the union needs a
// hand-written constructor and destructor, because a member with a non-trivial destructor deletes the implicit ones.
// The slot works in constant evaluation too, which a byte buffer with placement new and reinterpret_cast cannot.
// Build: g++ -std=c++26 -O1   (Compiler Explorer: g162, gsnapshot; clang2210 gives the same output)
// Prints "label=w-gizmo sizeof(slot<Impl>)=72 trivially default constructible: 0".
// The program has no macros and exits 0.
#include <cstdio>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>

struct Impl {
  int id;
  std::string name;
  std::string label;
};

template <class T>
class slot {
 public:
  constexpr slot() {}  // must be written: the union member would make the implicit one deleted
  constexpr ~slot() {}

  template <class... Args>
  constexpr T& emplace(Args&&... args) {
    return *std::construct_at(&value_, std::forward<Args>(args)...);
  }
  constexpr void reset() { std::destroy_at(&value_); }
  constexpr T& get() { return value_; }

 private:
  union {
    T value_;
  };
};

constexpr int kWidgetId = 7;

constexpr bool works_at_compile_time() {
  slot<Impl> s;
  s.emplace(Impl{.id = kWidgetId, .name = "gizmo", .label = "w-gizmo"});
  const bool ok = s.get().label == "w-gizmo";
  s.reset();
  return ok;
}
static_assert(works_at_compile_time());

int main() {
  slot<Impl> s;
  const Impl& impl = s.emplace(Impl{.id = kWidgetId, .name = "gizmo", .label = "w-gizmo"});
  std::printf("label=%s sizeof(slot<Impl>)=%zu trivially default constructible: %d\n", impl.label.c_str(),
              sizeof(slot<Impl>), static_cast<int>(std::is_trivially_default_constructible_v<slot<Impl>>));
  s.reset();
}
