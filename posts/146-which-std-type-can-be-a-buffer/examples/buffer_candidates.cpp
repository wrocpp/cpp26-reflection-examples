// verify: gcc-only
// Can std::inplace_vector<std::byte, N> hold a pimpl's Impl? It cannot: it stores a size counter next to its bytes and
// has the alignment of std::byte, so an Impl that needs 8-byte alignment cannot live in it. An aligned byte array of
// exactly sizeof(Impl) can.
// Build: g++ -std=c++26 -O1   (Compiler Explorer: g162 and gsnapshot. libc++ trunk had no <inplace_vector> on
//        2026-11-28.)
// Prints, for an Impl of 72 bytes aligned to 8 (libstdc++ 16.2 layout):
//   std::inplace_vector<std::byte, 72>        sizeof 73  alignof 1  can hold Impl: no
//   alignas(Impl) std::array<std::byte, 72>   sizeof 72  alignof 8  can hold Impl: yes
// The sizes are libstdc++'s choice; the standard fixes neither. The program has no macros and exits 0.
#include <array>
#include <cstddef>
#include <cstdio>
#include <inplace_vector>
#include <string>
#include <string_view>

struct Impl {
  int id;
  std::string name;
  std::string label;
};

struct aligned_bytes {
  alignas(Impl) std::array<std::byte, sizeof(Impl)> bytes;
};

using byte_vector = std::inplace_vector<std::byte, sizeof(Impl)>;

template <class Buffer, class T>
concept can_hold = sizeof(Buffer) >= sizeof(T) && alignof(Buffer) >= alignof(T);

template <class Buffer>
void report(std::string_view name) {
  std::printf("%-42.*s sizeof %zu  alignof %zu  can hold Impl: %s\n", static_cast<int>(name.size()), name.data(),
              sizeof(Buffer), alignof(Buffer), can_hold<Buffer, Impl> ? "yes" : "no");
}

int main() {
  report<byte_vector>("std::inplace_vector<std::byte, 72>");
  report<aligned_bytes>("alignas(Impl) std::array<std::byte, 72>");
}
