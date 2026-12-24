// verify: gcc-only
// Built with -fcontract-evaluation-semantic=ignore (see CMakeLists.txt).
//
// Build: cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build
// Run:   ./build/ignore_first bad      and      ./build/enforce_first bad
//
// Both programs are linked from the same two object files; only the order on
// the link line differs. With no argument the quantity is valid and both exit 0.
// With any argument it is -1: ignore_first prints it twice and exits 0, while
// enforce_first is terminated at the first call, in this file.
//
// Limits: run with GCC 16.2 and trunk on x86-64 Linux, with GNU ld and gold.
// Other compilers, linkers and platforms were not tried.
#include <cstdio>
#include <print>

#include "quantity.hpp"

int accept_in_strict_file(int quantity);

namespace {
constexpr int good_quantity{3};
constexpr int bad_quantity{-1};
}  // namespace

int main(int argc, char**)
{
    int const quantity{argc > 1 ? bad_quantity : good_quantity};

    std::println(stderr, "main.cpp (ignore) passes {}", quantity);
    std::println(stderr, "  accepted {}", accept_quantity(quantity));

    std::println(stderr, "strict.cpp (enforce) passes {}", quantity);
    std::println(stderr, "  accepted {}", accept_in_strict_file(quantity));
}
