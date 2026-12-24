// verify: gcc-only
// verify: gcc-options: -std=c++26 -O1 -g -fsanitize=address
//
// A reduced model of GHSA-j4m6-rm4m-6j95 (LVGL 9.0.0 to 9.6.0): a read from a file that is a
// block of memory copies one byte past the block. This is not LVGL code. It keeps the length
// arithmetic of lv_fs_read_cached() and nothing else.
//
// Build: g++ -std=c++26 -O1 -g -fsanitize=address memfs_read_past_end.cpp
// Run:   ./a.out        the fixed condition: three requests, 4 bytes each, exit 0
//        ./a.out old    the old condition: AddressSanitizer stops the second request
//
// Limits: the model has no file object, no seek and no driver, and the position never passes
// the end of the block.

#include <array>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <span>
#include <string_view>
#include <vector>

using Clamp = std::size_t (*)(std::size_t wanted, std::size_t remaining);

// `remaining` is one larger than the number of bytes left in the block.
constexpr std::size_t clamp_old(std::size_t wanted, std::size_t remaining) {
    return wanted > remaining ? remaining - 1 : wanted;
}

constexpr std::size_t clamp_fixed(std::size_t wanted, std::size_t remaining) {
    return wanted >= remaining ? remaining - 1 : wanted;
}

constexpr std::size_t block_size = 10;
constexpr std::size_t position = 6;
constexpr std::size_t bytes_left = block_size - position;  // 4
constexpr std::size_t remaining = bytes_left + 1;          // 5, as LVGL computes it
constexpr std::size_t well_past = 2;                       // bytes beyond what is left

static_assert(clamp_old(bytes_left + well_past, remaining) == bytes_left);  // clamped
static_assert(clamp_old(bytes_left + 1, remaining) > bytes_left);     // the bug
static_assert(clamp_fixed(bytes_left + 1, remaining) == bytes_left);  // the fix

// Two more than are left, one more than are left, exactly what is left.
constexpr std::array requests{bytes_left + well_past, bytes_left + 1, bytes_left};
constexpr std::size_t out_size = 16;

std::size_t read_at(std::span<const char> block, std::size_t from, std::span<char> out,
                    std::size_t wanted, Clamp clamp) {
    const std::size_t count = clamp(wanted, block.size() - from + 1);
    std::memcpy(out.data(), block.data() + from, count);
    return count;
}

int main(int argc, char** argv) {
    const bool old = argc > 1 && std::string_view{argv[1]} == "old";
    const Clamp clamp = old ? clamp_old : clamp_fixed;
    // A heap block of exactly block_size bytes, so AddressSanitizer sees its end.
    const std::vector<char> block{'0', '1', '2', '3', '4', '5', '6', '7', '8', '9'};
    std::array<char, out_size> out{};
    for (const std::size_t wanted : requests) {
        const std::size_t count = read_at(block, position, out, wanted, clamp);
        std::printf("asked for %zu at offset %zu, copied %zu\n", wanted, position, count);
        std::fflush(stdout);
    }
    return 0;
}
