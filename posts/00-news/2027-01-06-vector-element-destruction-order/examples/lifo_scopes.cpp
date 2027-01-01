// verify: gcc-only
// Scope guards that must close last-in first-out, held in a std::vector.
// Build: g++ -std=c++26 -O1 -g -fsanitize=address lifo_scopes.cpp
// Prints whether the "top" pointer is empty after an early return. Exits 0.
// With the argument "read" it also reads through a non-empty top; run that only
// under AddressSanitizer, which stops with heap-use-after-free on libstdc++.
// Limit: it shows the order of the standard library you build with, not a rule.

#include <memory>
#include <print>
#include <string_view>
#include <vector>

namespace {

struct Frame {
    const Frame* below;
    int depth;
};

struct Chain {
    const Frame* top{};
    int depth{};
};

// Saves chain.top on entry and restores it on exit, so guards must nest.
class Scope {
public:
    explicit Scope(Chain& chain)
        : chain_{&chain},
          frame_{std::make_unique<Frame>(Frame{.below = chain.top, .depth = ++chain.depth})} {
        chain.top = frame_.get();
    }
    Scope(Scope&&) = default;
    Scope& operator=(Scope&&) = delete;
    ~Scope() {
        if (frame_) {
            chain_->top = frame_->below;
        }
    }

private:
    Chain* chain_;
    std::unique_ptr<Frame> frame_;
};

// The fix: the owner states the order instead of inheriting the container's.
class LifoScopes {
public:
    LifoScopes() = default;
    LifoScopes(const LifoScopes&) = delete;
    LifoScopes& operator=(const LifoScopes&) = delete;
    ~LifoScopes() {
        while (!scopes_.empty()) {
            scopes_.pop_back();
        }
    }
    void emplace_back(Chain& chain) { scopes_.emplace_back(chain); }

private:
    std::vector<Scope> scopes_;
};

// Opens one scope per '['. Anything else is rejected with an early return.
template <class Scopes>
bool parse(Chain& chain, std::string_view input) {
    Scopes scopes{};
    for (const char symbol : input) {
        if (symbol != '[') {
            return false;
        }
        scopes.emplace_back(chain);
    }
    return true;
}

template <class Scopes>
void report(std::string_view name, bool read_top) {
    Chain chain{};
    const bool accepted = parse<Scopes>(chain, "[[[?");
    std::println("{}: accepted={}, top is {}", name, accepted,
                 chain.top == nullptr ? "empty" : "a destroyed frame");
    if (read_top && chain.top != nullptr) {
        std::println("  depth at top: {}", chain.top->depth);
    }
}

}  // namespace

int main(int argc, char** argv) {
    const bool read_top = argc > 1 && std::string_view{argv[1]} == "read";
    report<std::vector<Scope>>("std::vector<Scope>", read_top);
    report<LifoScopes>("LifoScopes", read_top);
}
