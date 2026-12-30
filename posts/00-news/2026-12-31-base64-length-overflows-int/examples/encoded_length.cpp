// verify: gcc-only
// The padded base64 length, 4 * ((len + 2) / 3) + 1, computed two ways.
//
// Build:  g++ -std=c++26 -Wall -Wextra -fsanitize=signed-integer-overflow encoded_length.cpp
// Output: the formula in int for two lengths where it overflows (the sanitizer
//         reports each operation on stderr), then the checked std::size_t result.
// Limits: it computes lengths only. Nothing is encoded and nothing large is allocated.
//         The values printed for int are undefined behaviour; other builds may differ.

#include <cstddef>
#include <cstdio>
#include <limits>
#include <numeric>
#include <optional>
#include <type_traits>

namespace {

constexpr int kBytesPerGroup = 3;
constexpr int kCharsPerGroup = 4;
constexpr int kTerminator = 1;
constexpr int kIntMax = std::numeric_limits<int>::max();

// The largest length whose encoded size, with the NUL, still fits in an int.
constexpr int kLargestIntLen = (kIntMax - kTerminator) / kCharsPerGroup * kBytesPerGroup;
constexpr int kFirstBadLen = kLargestIntLen + 1;

constexpr int encoded_length_int(int len) {
    return kCharsPerGroup * ((len + (kBytesPerGroup - 1)) / kBytesPerGroup) + kTerminator;
}

// Empty when the result does not fit in std::size_t. The real length is never the
// maximum value of the type, so a saturated result always means overflow.
constexpr std::optional<std::size_t> encoded_length(std::size_t len) {
    const std::size_t groups = len / kBytesPerGroup + (len % kBytesPerGroup != 0);
    const std::size_t chars = std::saturating_mul(groups, std::size_t{kCharsPerGroup});
    const std::size_t total = std::saturating_add(chars, std::size_t{kTerminator});
    if (total == std::numeric_limits<std::size_t>::max()) return std::nullopt;
    return total;
}

// Overflow is not a constant expression, so the concept is false for those lengths.
template <int Len>
concept fits_in_int =
    requires { typename std::integral_constant<int, encoded_length_int(Len)>; };

static_assert(kLargestIntLen == 1'610'612'733);
static_assert(fits_in_int<kLargestIntLen>);
static_assert(!fits_in_int<kFirstBadLen>);
static_assert(encoded_length(kFirstBadLen) == 2'147'483'649U);
static_assert(encoded_length(kIntMax) == 2'863'311'533U);
static_assert(!encoded_length(std::numeric_limits<std::size_t>::max()));

void show(int len) {
    // Read through volatile so the compiler cannot fold the arithmetic.
    volatile int runtime_len = len;
    const int in_int = encoded_length_int(runtime_len);
    std::printf("len %d\n  int     %d\n", len, in_int);
    if (const auto checked = encoded_length(static_cast<std::size_t>(runtime_len)))
        std::printf("  size_t  %zu\n", *checked);
}

}  // namespace

int main() {
    show(kFirstBadLen);
    show(kIntMax);
}
