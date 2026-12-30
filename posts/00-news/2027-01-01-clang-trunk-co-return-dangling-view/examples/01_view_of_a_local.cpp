// verify: ce-only
// Build: clang++ -std=c++23 -Wlifetime-safety 01_view_of_a_local.cpp  (Clang trunk; 23.1.0 accepts it and does not warn)
// Prints: with no argument, a greeting that lives in a literal, and exits 0.
// With "annotated" or "plain" it reads a view of a destroyed local; build with -fsanitize=address to see it.
// Limits: the two dangling paths are undefined behaviour. The tasks start eagerly and never suspend before the end.

#include <coroutine>
#include <cstdio>
#include <exception>
#include <string>
#include <string_view>
#include <utility>

namespace {

template <class Promise>
class Task {
public:
    using promise_type = Promise;

    explicit Task(std::coroutine_handle<Promise> handle) : handle_{handle} {}
    Task(Task&& other) noexcept : handle_{std::exchange(other.handle_, {})} {}
    Task& operator=(Task&&) = delete;
    ~Task() {
        if (handle_) handle_.destroy();
    }

    std::string_view get() const { return handle_.promise().value; }

private:
    std::coroutine_handle<Promise> handle_{};
};

struct PromiseBase {
    std::string_view value{};

    auto get_return_object(this auto& self) {
        using Promise = std::remove_reference_t<decltype(self)>;
        return Task<Promise>{std::coroutine_handle<Promise>::from_promise(self)};
    }
    std::suspend_never initial_suspend() noexcept { return {}; }
    std::suspend_always final_suspend() noexcept { return {}; }
    void unhandled_exception() { std::terminate(); }
};

// The annotation says: this promise keeps what return_value receives.
struct AnnotatedPromise : PromiseBase {
    void return_value(std::string_view v [[clang::lifetime_capture_by_this]]) { value = v; }
};

// The same body without the annotation.
struct PlainPromise : PromiseBase {
    void return_value(std::string_view v) { value = v; }
};

constexpr auto* kGreeting = "a greeting long enough to live on the heap";

Task<AnnotatedPromise> greet_annotated() {
    std::string local = kGreeting;
    co_return local;  // Clang trunk warns here
}

Task<PlainPromise> greet_plain() {
    std::string local = kGreeting;
    co_return local;  // the same bug, no warning
}

Task<AnnotatedPromise> greet_literal() {
    co_return "hello from a literal";
}

// Reads every character in our own code, so AddressSanitizer checks each read.
void print(std::string_view text) {
    for (const char c : text) std::putchar(c);
    std::putchar('\n');
}

}  // namespace

int main(int argc, char** argv) {
    const std::string_view mode = argc > 1 ? argv[1] : "";
    if (mode == "annotated") {
        print(greet_annotated().get());
    } else if (mode == "plain") {
        print(greet_plain().get());
    } else {
        print(greet_literal().get());
    }
}
