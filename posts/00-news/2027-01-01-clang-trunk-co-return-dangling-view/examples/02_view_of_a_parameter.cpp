// verify: ce-only
// Build: clang++ -std=c++23 -Wlifetime-safety 02_view_of_a_parameter.cpp  (Clang trunk)
// Prints: with no argument, the name while the task is alive, and exits 0.
// With "bug" it reads the view after the task is destroyed; build with -fsanitize=address to see it.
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

// The parameter is copied into the coroutine frame and lives as long as the frame.
Task echo(std::string name) {
    co_return name;  // Clang trunk warns here
}

constexpr auto* kName = "a name long enough to live on the heap, not inline";

// Reads every character in our own code, so AddressSanitizer checks each read.
void print(std::string_view text) {
    for (const char c : text) std::putchar(c);
    std::putchar('\n');
}

}  // namespace

int main(int argc, char** argv) {
    const std::string_view mode = argc > 1 ? argv[1] : "";
    if (mode == "bug") {
        const std::string_view after = echo(kName).get();  // the task dies here
        print(after);
    } else {
        const Task task = echo(kName);
        print(task.get());  // the frame, and the parameter in it, are alive
    }
}
