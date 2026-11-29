// verify: gcc-only
// The precondition of records_per_template.cpp moved into one plain function: one violation record in .data.
//
// Build for a Cortex-M4 and read the assembly:
//   arm-none-eabi-g++ -std=c++26 -mcpu=cortex-m4 -mthumb -Os -fcontracts -fno-exceptions -g0 -S check_outside_template.cpp
// With GCC 16.2 and enforce the .data section holds one 20-byte record and one 16-byte source location, and
// the name in .rodata.str1.1 is "void {anonymous}::check_non_negative(int)", the same for every Scale.
// GCC keeps a record for each function a check is written in, not for each call of that function.
//
// Runs on a host too: g++ -std=c++26 -fcontracts check_outside_template.cpp && ./a.out exits 0 and prints nothing.

namespace {

constexpr int kDouble = 2;
constexpr int kTriple = 3;
constexpr int kFive = 5;
constexpr int kSeven = 7;
constexpr int kSumOfScales = kDouble + kTriple + kFive + kSeven;

// The check, written once, outside the template.
void check_non_negative(int value)
  pre(value >= 0)
{
}

template <int Scale>
int scaled(int value) {
  check_non_negative(value);
  return value * Scale;
}

}  // namespace

int sum_of_scaled(int value) {
  return scaled<kDouble>(value) + scaled<kTriple>(value) + scaled<kFive>(value) + scaled<kSeven>(value);
}

int main(int argc, char**) {
  return sum_of_scaled(argc) == kSumOfScales * argc ? 0 : 1;
}
