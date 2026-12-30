// verify: gcc-only
// One file, for reading the assembly of ask() without and with the new option.
// Build: g++ -std=c++23 -O2 -fwhole-program [-fcomplete-class-hierarchy] one_file.cpp
// Prints nothing and exits 0.
// Limit: the option exists only on GCC trunk (checked on gsnapshot, 2026-12-30).

inline constexpr int normal_priority = 1;

struct Handler {
    virtual int priority() const { return normal_priority; }
    virtual ~Handler() = default;
};

// noipa: GCC must compile this as if the object could come from anywhere.
[[gnu::noipa]] int ask(const Handler& handler) { return handler.priority(); }

int main()
{
    const Handler local{};
    return ask(local) - normal_priority;
}
