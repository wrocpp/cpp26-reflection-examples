// verify: gcc-only
// Build: g++ -std=c++26 -fcontracts contracts-macro.cpp
// Prints the two contracts feature-test macros.
// Limit: GCC only. On a compiler without the macros this file does not compile.
#include <cstdio>
#include <version>

namespace {
constexpr long kFirstContracts = 202502L;

static_assert(__cpp_contracts >= kFirstContracts);
}  // namespace

int main() {
    std::printf("__cpp_contracts        %ld\n", static_cast<long>(__cpp_contracts));
    std::printf("__cpp_lib_contracts    %ld\n", static_cast<long>(__cpp_lib_contracts));
}
