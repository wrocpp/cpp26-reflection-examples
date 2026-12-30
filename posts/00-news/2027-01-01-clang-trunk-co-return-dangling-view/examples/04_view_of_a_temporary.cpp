// verify: ce-only
// Build: clang++ -std=c++23 04_view_of_a_temporary.cpp  (no lifetime flag; Clang 23.1.0 and trunk warn)
// Prints: with no argument, one line, and exits 0. With "bug" it reads a view of a destroyed temporary.
// Limits: the "bug" path is undefined behaviour.

#include <coroutine>
#include <cstdio>
#include <exception>
#include <string>
#include <string_view>
#include <utility>

namespace {

struct Task {
    struct promise_type {
        std::string_view value{};
        Task get_return_object() { return Task{std::coroutine_handle<promise_type>::from_promise(*this)}; }
        std::suspend_never initial_suspend() noexcept { return {}; }
        std::suspend_always final_suspend() noexcept { return {}; }
        void unhandled_exception() { std::terminate(); }
        void return_value(std::string_view v [[clang::lifetime_capture_by_this]]) { value = v; }
    };

    explicit Task(std::coroutine_handle<promise_type> handle) : handle_{handle} {}
    Task(Task&& other) noexcept : handle_{std::exchange(other.handle_, {})} {}
    Task& operator=(Task&&) = delete;
    ~Task() {
        if (handle_) handle_.destroy();
    }

    std::string_view get() const { return handle_.promise().value; }

private:
    std::coroutine_handle<promise_type> handle_{};
};

constexpr auto* kName = "a temporary long enough to live on the heap";

Task temporary() {
    co_return std::string(kName);  // -Wdangling-capture, on by default
}

// Reads every character in our own code, so AddressSanitizer checks each read.
void print(std::string_view text) {
    for (const char c : text) std::putchar(c);
    std::putchar('\n');
}

}  // namespace

int main(int argc, char** argv) {
    const std::string_view mode = argc > 1 ? argv[1] : "";
    if (mode == "bug") {
        print(temporary().get());
    } else {
        print("run with the argument: bug");
    }
}
