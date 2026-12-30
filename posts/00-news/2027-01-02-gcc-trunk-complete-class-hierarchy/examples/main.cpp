// verify: gcc-only
// Build: see CMakeLists.txt.
// Prints the priority of a local Handler and of the one the library returns.
// Correct output: "local 1, from the library 9". With -fcomplete-class-hierarchy
// the program prints 1 for both and exits 0.
// Limit: the option exists only on GCC trunk (checked on gsnapshot, 2026-12-30).

#include "handler.hpp"

#include <print>

// noipa: GCC must compile this as if the object could come from anywhere.
[[gnu::noipa]] int ask(const Handler& handler) { return handler.priority(); }

int main()
{
    const Handler local{};
    std::println("local {}, from the library {}", ask(local), ask(from_library()));
}
