// verify: gcc-only
// Build: g++ -std=c++26 -fcontracts -fcontract-evaluation-semantic=ignore enforced-label.cpp
// Needs a GCC with the P4451R2 label (trunk 17.0.0 20261228; GCC 16.2 rejects the syntax).
// Prints the result of an unlabelled and a labelled call. The argument "bad" then breaks
// the labelled precondition, which ends the program although the build ignores contracts.
// Limit: one function per label; redeclarations and templates are not covered.
#include <contracts>
#include <cstdio>
#include <string_view>

namespace {
constexpr long kContractsWithLabel = 202611L;
constexpr int kGood = 1;
constexpr int kBad = -1;

static_assert(__cpp_contracts >= kContractsWithLabel);

int unlabelled(int value)
    pre(value > 0)
{
    return value;
}

int labelled(int value)
    pre<std::contracts::controls::enforced>(value > 0)
{
    return value;
}
}  // namespace

int main(int argc, char** argv) {
    std::printf("unlabelled(-1) returns %d\n", unlabelled(kBad));
    std::printf("labelled(1) returns %d\n", labelled(kGood));
    std::fflush(stdout);
    if (argc > 1 && std::string_view{argv[1]} == "bad") {
        std::printf("labelled(-1) returns %d\n", labelled(kBad));
    }
}
