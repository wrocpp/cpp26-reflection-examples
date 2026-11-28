// verify: gcc-only
// How much the standard library's own type-erased wrappers keep inline: the size of std::function, std::any,
// std::move_only_function and std::copyable_function, and the heap allocations to store a callable of 8, 16, 24 and 32
// bytes. Allocations are counted by a replaced operator new while the wrapper is alive.
// Build: g++ -std=c++26 -O1   (Compiler Explorer: g162 and gsnapshot)
// The numbers are libstdc++ 16.2's choices; the standard fixes none of them. With -Wall GCC 16.2 reports
// -Wmismatched-new-delete on the replaced operators, although the pair is matched, so the build above has no -Wall.
// The program has no macros and exits 0.
#include <any>
#include <array>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <new>
#include <string_view>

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

constexpr std::size_t kIntsIn8Bytes = 2;
constexpr std::size_t kIntsIn16Bytes = 4;
constexpr std::size_t kIntsIn24Bytes = 6;
constexpr std::size_t kIntsIn32Bytes = 8;

template <std::size_t N>
struct callable {
  std::array<int, N> payload;
  void operator()() const {}
};

template <class Wrapper, class Callable>
std::size_t allocations_to_store() {
  counters::allocations = 0;
  Wrapper w{Callable{}};
  keep(w);
  return counters::allocations;
}

template <class Wrapper>
void report(std::string_view name) {
  std::printf("%-32.*s sizeof %2zu  allocations for 8/16/24/32 bytes: %zu %zu %zu %zu\n",
              static_cast<int>(name.size()), name.data(), sizeof(Wrapper),
              allocations_to_store<Wrapper, callable<kIntsIn8Bytes>>(),
              allocations_to_store<Wrapper, callable<kIntsIn16Bytes>>(),
              allocations_to_store<Wrapper, callable<kIntsIn24Bytes>>(),
              allocations_to_store<Wrapper, callable<kIntsIn32Bytes>>());
}

int main() {
  report<std::function<void()>>("std::function<void()>");
  report<std::any>("std::any");
  report<std::move_only_function<void()>>("std::move_only_function<void()>");
  report<std::copyable_function<void()>>("std::copyable_function<void()>");
}
