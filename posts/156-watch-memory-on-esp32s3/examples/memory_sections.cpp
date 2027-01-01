// verify: gcc-only
// Which section does const, constexpr, constinit or nothing at all give an object? The answer is in
// the object file, so read it with readelf and nm.
// Build for the chip family of the watch:
//   xtensa-esp32s3-elf-g++ -std=c++26 -O2 -fdata-sections -fno-exceptions -c memory_sections.cpp
// Run on a host: g++ -std=c++26 -O2 memory_sections.cpp  (prints the sizes of the objects)
// Limits: an object file has input sections only. Which memory of a chip each one reaches is decided
// by the linker script, here ESP-IDF's, and this file does not show that step.
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>

constexpr std::size_t kSteps = 256;       // entries of a table
constexpr std::size_t kTileSide = 256;    // pixels, one tile of a slippy map
constexpr std::size_t kTilePixels = kTileSide * kTileSide;
constexpr std::uint16_t kStep = 257;      // spreads 256 steps over 16 bits
constexpr std::uint32_t kBoardRevision = 3;  // what the host run reads back

using ramp = std::array<std::uint16_t, kSteps>;
using tile = std::array<std::uint16_t, kTilePixels>;  // RGB565

consteval ramp make_ramp() {
  ramp out{};
  std::uint16_t value = 0;
  for (auto& entry : out) {
    entry = value;
    value = static_cast<std::uint16_t>(value + kStep);
  }
  return out;
}

// Stands for a value that only the running chip knows, such as a strapping pin.
volatile std::uint32_t strap_register = kBoardRevision;
std::uint32_t read_strap() { return strap_register; }

// Read-only: .rodata
extern const ramp ramp_const = make_ramp();
// Never used: a constexpr variable that nobody needs leaves nothing behind.
constexpr ramp ramp_unused = make_ramp();
// Writable, with a value from the compiler: .data
constinit ramp ramp_constinit = make_ramp();
// Writable and all zero: .bss
constinit tile tile_internal{};
// The same, sent by name to the section that ESP-IDF puts in external RAM. No initializer on purpose:
// GCC 16.1 for the ESP32-S3 warns about one.
[[gnu::section(".ext_ram.bss")]] tile tile_external;
// const, but its value exists only at run time: .bss, and start-up code that writes it
extern const std::uint32_t revision_const = read_strap();
// A pointer that may be changed: .data. A pointer that may not: .rodata
extern const char* name_loose;
const char* name_loose = "walk";
extern const char* const name_fixed = "run";

int main() {
  std::printf("ramp_const     %u bytes\n", static_cast<unsigned>(sizeof ramp_const));
  std::printf("ramp_constinit %u bytes\n", static_cast<unsigned>(sizeof ramp_constinit));
  std::printf("tile_internal  %u bytes\n", static_cast<unsigned>(sizeof tile_internal));
  std::printf("tile_external  %u bytes\n", static_cast<unsigned>(sizeof tile_external));
  std::printf("revision_const %u\n", static_cast<unsigned>(revision_const));
}
