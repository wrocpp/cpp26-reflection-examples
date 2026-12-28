// verify: gcc-only
//
// How many bytes does a heapsort compare when two long strings are in the input?
//
// The input is many one-byte strings "b" followed by two equal strings of 'a'.
// The number of short strings and the length of the long ones are both n, so the
// input size grows in step with n. std::make_heap plus std::sort_heap run the
// heapsort that std::sort falls back to, on its own. This isolates that phase:
// std::sort gets there only after its quicksort exceeds a depth limit.
// std::stable_sort sorts the same input for comparison.
//
// The comparator counts its calls, the calls that met both long strings, and the
// bytes it had to look at. The byte count is computed, not timed.
//
// Build: g++ -std=c++26 -O2 heapsort_bytes.cpp
//        clang++ -std=c++26 -O2 -stdlib=libc++ heapsort_bytes.cpp
// Limits: one input shape, chosen to be bad. It says nothing about typical data.

#include <algorithm>
#include <cstddef>
#include <print>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

namespace {

constexpr std::size_t kLongKeys = 2;
constexpr std::size_t kFirstSize = 2048;
constexpr std::size_t kLastSize = 16384;
constexpr std::size_t kGrowth = 2;
constexpr char kShortByte = 'b';
constexpr char kLongByte = 'a';

struct Meter {
    std::size_t comparisons{};
    std::size_t longPairs{};
    std::size_t bytes{};
};

// operator< on std::string, with the work it does written down.
struct CountingLess {
    Meter* meter;

    bool operator()(std::string_view a, std::string_view b) const {
        const auto [end_a, end_b] = std::ranges::mismatch(a, b);
        const auto common = static_cast<std::size_t>(end_a - a.begin());
        const bool differed = end_a != a.end() && end_b != b.end();
        ++meter->comparisons;
        meter->longPairs += a.size() > 1 && b.size() > 1;
        meter->bytes += common + (differed ? 1 : 0);
        return a < b;
    }
};

std::vector<std::string> make_input(std::size_t n) {
    std::vector<std::string> keys(n + kLongKeys, std::string(1, kShortByte));
    std::ranges::fill(keys | std::views::drop(n), std::string(n, kLongByte));
    return keys;
}

std::size_t total_bytes(const std::vector<std::string>& keys) {
    return std::ranges::fold_left(keys | std::views::transform(&std::string::size),
                                  std::size_t{}, std::plus{});
}

Meter measure_heapsort(std::vector<std::string> keys) {
    Meter meter{};
    std::ranges::make_heap(keys, CountingLess{&meter});
    std::ranges::sort_heap(keys, CountingLess{&meter});
    return meter;
}

Meter measure_stable_sort(std::vector<std::string> keys) {
    Meter meter{};
    std::ranges::stable_sort(keys, CountingLess{&meter});
    return meter;
}

void print_row(std::string_view name, std::size_t input, const Meter& meter) {
    std::println("{:<12} {:>7} {:>11} {:>10} {:>12}", name, input,
                 meter.comparisons, meter.longPairs, meter.bytes);
}

}  // namespace

int main() {
    std::println("{:<12} {:>7} {:>11} {:>10} {:>12}", "algorithm", "input",
                 "comparisons", "long-long", "bytes seen");
    for (std::size_t n = kFirstSize; n <= kLastSize; n *= kGrowth) {
        const std::vector<std::string> keys = make_input(n);
        const std::size_t input = total_bytes(keys);
        print_row("heapsort", input, measure_heapsort(keys));
        print_row("stable_sort", input, measure_stable_sort(keys));
    }
}
