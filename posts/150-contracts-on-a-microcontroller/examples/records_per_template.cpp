// verify: gcc-only
// One precondition in a function template, four instantiations: four violation records in .data.
//
// Build for a Cortex-M4 and read the assembly:
//   arm-none-eabi-g++ -std=c++26 -mcpu=cortex-m4 -mthumb -Os -fcontracts -fno-exceptions -g0 -S records_per_template.cpp
// With GCC 16.2 and the default semantic (enforce) the .data section holds four 20-byte records and four
// 16-byte source locations, 144 bytes of RAM. .rodata.str1.1 holds the four full function names, template
// argument included: "int {anonymous}::scaled(int) [with int Scale = 2]" and so on.
// Add -fcontract-evaluation-semantic=quick_enforce and both are gone: a failed check calls std::terminate.
//
// Runs on a host too: g++ -std=c++26 -fcontracts records_per_template.cpp && ./a.out exits 0 and prints nothing.

namespace {

constexpr int kDouble = 2;
constexpr int kTriple = 3;
constexpr int kFive = 5;
constexpr int kSeven = 7;
constexpr int kSumOfScales = kDouble + kTriple + kFive + kSeven;

template <int Scale>
int scaled(int value)
  pre(value >= 0)
{
  return value * Scale;
}

}  // namespace

// Four instantiations of scaled, so four checks with their own records.
int sum_of_scaled(int value) {
  return scaled<kDouble>(value) + scaled<kTriple>(value) + scaled<kFive>(value) + scaled<kSeven>(value);
}

// argc is 1 when the program runs without arguments, so the checks see a value the compiler cannot fold.
int main(int argc, char**) {
  return sum_of_scaled(argc) == kSumOfScales * argc ? 0 : 1;
}
