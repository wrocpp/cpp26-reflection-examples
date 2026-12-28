// verify: gcc-only
//
// The same strings, two orders, one std::sort. libstdc++ only.
//
// In the crafted order, the median-of-3 quicksort inside libstdc++'s std::sort
// removes two elements per level until it reaches its depth limit. It then hands
// the rest to heapsort, where the two equal long strings meet again and again.
// The layout follows the technique of https://github.com/tczajka/slow-sort and
// depends on how GCC's library picks pivots. Another library needs another one.
// The other order is the same strings shuffled with a fixed seed.
//
// The comparator counts its calls, the calls that met both long strings, and the
// bytes it had to look at. The byte count is computed, not timed.
//
// Build: g++ -std=c++26 -O2 std_sort_order.cpp

#include <algorithm>
#include <bit>
#include <cstddef>
#include <print>
#include <random>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

namespace {

constexpr std::size_t kLongKeys = 2;
constexpr std::size_t kFrontKeys = 2;
// libstdc++ allows 2 * log2(n) levels, and the crafted order spends 2 per level.
constexpr std::size_t kTailKeysPerLog = 4;
constexpr std::size_t kFirstSize = 2048;
constexpr std::size_t kLastSize = 16384;
constexpr std::size_t kGrowth = 2;
constexpr unsigned kSeed = 1;
constexpr char kShortByte = 'b';
constexpr char kLongByte = 'a';
// Steering keys are two letters starting at 'c', so they sort after the rest.
constexpr char kSteerFirst = 'c';
constexpr char kSteerSecond = 'a';
constexpr std::size_t kLetters = 26;

struct Meter {
    std::size_t comparisons{};
    std::size_t longPairs{};
    std::size_t bytes{};
};

struct CountingLess {
    Meter* meter;
    std::size_t longSize;

    bool operator()(std::string_view a, std::string_view b) const {
        const auto [end_a, end_b] = std::ranges::mismatch(a, b);
        const auto common = static_cast<std::size_t>(end_a - a.begin());
        const bool differed = end_a != a.end() && end_b != b.end();
        ++meter->comparisons;
        meter->longPairs += a.size() == longSize && b.size() == longSize;
        meter->bytes += common + (differed ? 1 : 0);
        return a < b;
    }
};

std::string steering_key(std::size_t index) {
    return {static_cast<char>(kSteerFirst + index / kLetters),
            static_cast<char>(kSteerSecond + index % kLetters)};
}

std::size_t tail_keys(std::size_t n) {
    const std::size_t without_tail = n + kLongKeys + kFrontKeys;
    std::size_t tail = 0;
    std::size_t next = kTailKeysPerLog * (std::bit_width(without_tail) - 1);
    while (next != tail) {
        tail = next;
        next = kTailKeysPerLog * (std::bit_width(without_tail + tail) - 1);
    }
    return tail;
}

// Layout: the two largest keys, n short keys, the two long keys, the tail.
std::vector<std::string> crafted_order(std::size_t n) {
    const std::size_t tail = tail_keys(n);
    std::vector<std::string> keys(kFrontKeys + n + kLongKeys + tail,
                                  std::string(1, kShortByte));
    keys[0] = steering_key(tail + 1);
    keys[1] = steering_key(tail);
    std::ranges::fill(keys | std::views::drop(kFrontKeys + n) |
                          std::views::take(kLongKeys),
                      std::string(n, kLongByte));
    std::ranges::copy(std::views::iota(std::size_t{}, tail) |
                          std::views::transform(steering_key),
                      keys.end() - static_cast<std::ptrdiff_t>(tail));
    return keys;
}

std::vector<std::string> shuffled(std::vector<std::string> keys) {
    std::ranges::shuffle(keys, std::mt19937{kSeed});
    return keys;
}

Meter measure_sort(std::vector<std::string> keys, std::size_t longSize) {
    Meter meter{};
    std::ranges::sort(keys, CountingLess{&meter, longSize});
    return meter;
}

void print_row(std::string_view order, std::size_t input, const Meter& meter) {
    std::println("{:<9} {:>7} {:>11} {:>10} {:>12}", order, input,
                 meter.comparisons, meter.longPairs, meter.bytes);
}

}  // namespace

int main() {
    std::println("{:<9} {:>7} {:>11} {:>10} {:>12}", "order", "input",
                 "comparisons", "long-long", "bytes seen");
    for (std::size_t n = kFirstSize; n <= kLastSize; n *= kGrowth) {
        const std::vector<std::string> keys = crafted_order(n);
        const std::size_t input = std::ranges::fold_left(
            keys | std::views::transform(&std::string::size), std::size_t{},
            std::plus{});
        print_row("crafted", input, measure_sort(keys, n));
        print_row("shuffled", input, measure_sort(shuffled(keys), n));
    }
}
