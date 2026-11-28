// verify: gcc-only
// The same slot with C++26 trivial unions (P3074R7): a union whose member has a non-trivial constructor and destructor
// now gets a trivial default constructor and destructor, so the hand-written ones go away and the union is trivially
// default constructible.
// Build: g++ -std=c++26 -O1   (Compiler Explorer: gsnapshot only on 2026-11-28. g162 and clang_trunk reject the file:
//        the union's default constructor is deleted there. The errors are quoted in the README.)
// Prints "label=w-gizmo sizeof(slot<Impl>)=72 trivially default constructible: union 1, slot 1".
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
union trivial_storage {
  T value;
};

template <class T>
class slot {
 public:
  template <class... Args>
  constexpr T& emplace(Args&&... args) {
    return *std::construct_at(&storage_.value, std::forward<Args>(args)...);
  }
  constexpr void reset() { std::destroy_at(&storage_.value); }
  constexpr T& get() { return storage_.value; }

 private:
  trivial_storage<T> storage_;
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
  std::printf("label=%s sizeof(slot<Impl>)=%zu trivially default constructible: union %d, slot %d\n",
              impl.label.c_str(), sizeof(slot<Impl>),
              static_cast<int>(std::is_trivially_default_constructible_v<trivial_storage<Impl>>),
              static_cast<int>(std::is_trivially_default_constructible_v<slot<Impl>>));
  s.reset();
}
