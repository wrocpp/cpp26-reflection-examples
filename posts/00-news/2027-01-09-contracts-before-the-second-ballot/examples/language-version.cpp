// verify: gcc-only
// Build: g++ -std=c++26 language-version.cpp
// Prints the value of __cplusplus and three tests against it.
// Limit: the value names a language mode. It does not say which features are implemented.
#include <cstdio>

namespace {
constexpr long kLanguage = __cplusplus;
constexpr long kCpp23 = 202302L;
constexpr long kFirstDis = 202603L;
constexpr long kSecondDis = 202611L;

static_assert(kLanguage > kCpp23);

constexpr const char* yes_or_no(bool value) { return value ? "yes" : "no"; }
}  // namespace

int main() {
    std::printf("__cplusplus            %ld\n", kLanguage);
    std::printf("newer than C++23       %s\n", yes_or_no(kLanguage > kCpp23));
    std::printf("equal to 202603L       %s\n", yes_or_no(kLanguage == kFirstDis));
    std::printf("at least 202611L       %s\n", yes_or_no(kLanguage >= kSecondDis));
}
