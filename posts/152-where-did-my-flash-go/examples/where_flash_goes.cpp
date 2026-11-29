// verify: gcc-only
// Where did my flash go? Three common sources of size in one object file, and how the tools name them.
//
// Build (Compiler Explorer, ARM GCC 16.2.0 unknown-eabi, id armug1620), with "Compile to binary object":
//   -std=c++26 -mcpu=cortex-m4 -mthumb -Os -fno-exceptions
// Tools on the object: nm (-S --size-sort -C), readelf (-S -W) and strings (-a).
// The same file runs on x86-64 GCC 16.2 (g162) with -std=c++26 -Os and prints what it stored.
//
// What the tools show (see README.md for the measured output):
//   - ramp_in_ram sits in .data: its initial bytes take flash, and the copy takes RAM.
//   - ramp_in_flash sits in .rodata: flash only. Same values, one keyword apart.
//   - at_or_report has one copy of its code for each instantiation, and each copy keeps its own
//     name, template arguments included, in the string pool .rodata.str1.1.
// Limits: an object file shows what the compiler emitted, not what the linker keeps. The link map
// and nm on the ELF answer that; the scripts in ../tools read both.
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <source_location>
#include <string_view>

namespace demo {

inline constexpr std::size_t kSteps         = 64;
inline constexpr std::uint32_t kFullScale   = 1000;
inline constexpr std::size_t kSmallTable    = 8;
inline constexpr std::size_t kOutOfRange    = kSteps + 1;

consteval std::array<std::uint16_t, kSteps> make_ramp() {
  std::array<std::uint16_t, kSteps> out{};
  for (std::size_t i = 0; i < kSteps; ++i) {
    out[i] = static_cast<std::uint16_t>(i * kFullScale / (kSteps - 1));
  }
  return out;
}

// Never written after start-up, but declared without const: .data (flash for the image, RAM for the copy).
constinit std::array<std::uint16_t, kSteps> ramp_in_ram = make_ramp();

// The same values, declared const: .rodata, flash only.
extern const std::array<std::uint16_t, kSteps> ramp_in_flash = make_ramp();

// A check that reports where it failed. Each instantiation is its own code, and its name
// (with every template argument) is a separate string in the pool.
using report_fn = void (*)(std::string_view where);

template <class T, std::size_t N>
T at_or_report(const std::array<T, N>& values, std::size_t index, report_fn report) {
  if (index < N) {
    return values[index];
  }
  report(std::source_location::current().function_name());
  return T{};
}

template std::uint16_t at_or_report(const std::array<std::uint16_t, kSteps>&, std::size_t, report_fn);
template std::uint8_t at_or_report(const std::array<std::uint8_t, kSmallTable>&, std::size_t, report_fn);
template std::int32_t at_or_report(const std::array<std::int32_t, kSmallTable>&, std::size_t, report_fn);

}  // namespace demo

namespace {

std::size_t name_bytes = 0;

void count_name(std::string_view where) {
  name_bytes += where.size() + 1;  // the terminating null is stored too
  std::printf("reported from: %.*s\n", static_cast<int>(where.size()), where.data());
}

}  // namespace

int main() {
  constexpr std::array<std::uint8_t, demo::kSmallTable> small{};
  constexpr std::array<std::int32_t, demo::kSmallTable> wide{};
  (void)demo::at_or_report(demo::ramp_in_flash, demo::kOutOfRange, count_name);
  (void)demo::at_or_report(small, demo::kOutOfRange, count_name);
  (void)demo::at_or_report(wide, demo::kOutOfRange, count_name);
  std::printf("table bytes: %zu in .data, %zu in .rodata\n", sizeof demo::ramp_in_ram, sizeof demo::ramp_in_flash);
  std::printf("name bytes: %zu for 3 instantiations\n", name_bytes);
  return demo::ramp_in_ram[demo::kSteps - 1] == demo::kFullScale ? 0 : 1;
}
