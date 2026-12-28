// verify: gcc-only
// Prints the order in which a library destroys three elements.
// Build: g++ -std=c++26 -O1 destruction_order.cpp
// Prints one line per operation. Exits 0.
// Limit: these are observations of one build, not guarantees. Only pop_back and
// the built-in array inside std::array have an order you can rely on.

#include <array>
#include <cstdio>
#include <deque>
#include <list>
#include <string_view>
#include <vector>

namespace {

class Noisy {
public:
    explicit Noisy(int id) : id_{id} {}
    Noisy(const Noisy&) = delete;
    Noisy& operator=(const Noisy&) = delete;
    Noisy(Noisy&& other) noexcept : id_{other.id_} { other.id_ = 0; }
    Noisy& operator=(Noisy&&) = delete;
    ~Noisy() {
        if (id_ != 0) {
            std::printf(" %d", id_);
        }
    }

private:
    int id_;
};

constexpr std::array kIds{1, 2, 3};

template <class Container>
Container filled() {
    Container items{};
    if constexpr (requires { items.reserve(kIds.size()); }) {
        items.reserve(kIds.size());
    }
    for (const int id : kIds) {
        items.emplace_back(id);
    }
    return items;
}

template <class Container, class Operation>
void show(const char* label, Operation operation) {
    {
        Container items = filled<Container>();
        std::printf("%-20s", label);
        operation(items);
    }
    std::puts("");
}

}  // namespace

int main() {
    const auto leave_scope = [](auto&) {};
    show<std::vector<Noisy>>("vector destructor", leave_scope);
    show<std::vector<Noisy>>("vector clear", [](auto& items) { items.clear(); });
    show<std::vector<Noisy>>("vector pop_back", [](auto& items) {
        while (!items.empty()) {
            items.pop_back();
        }
    });
    show<std::deque<Noisy>>("deque destructor", leave_scope);
    show<std::list<Noisy>>("list destructor", leave_scope);
    {
        const std::array<Noisy, kIds.size()> items{Noisy{1}, Noisy{2}, Noisy{3}};
        std::printf("%-20s", "array destructor");
    }
    std::puts("");
}
