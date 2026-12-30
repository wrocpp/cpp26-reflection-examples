// verify: ce-only
// Build: clang++ -std=c++23 -Wlifetime-safety 03_generic_promise.cpp  (Clang trunk)
// Prints: four correct results and exits 0. Every coroutine here returns an owning value.
// The warnings come only from the promise that takes a reference parameter.

#include <coroutine>
#include <cstdio>
#include <exception>
#include <string>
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

    const auto& get() const { return handle_.promise().value; }

private:
    std::coroutine_handle<Promise> handle_{};
};

template <class T>
struct PromiseBase {
    T value{};

    auto get_return_object(this auto& self) {
        using Promise = std::remove_reference_t<decltype(self)>;
        return Task<Promise>{std::coroutine_handle<Promise>::from_promise(self)};
    }
    std::suspend_never initial_suspend() noexcept { return {}; }
    std::suspend_always final_suspend() noexcept { return {}; }
    void unhandled_exception() { std::terminate(); }
};

// By value: right for owning and for view types.
template <class T>
struct ByValue : PromiseBase<T> {
    void return_value(T v [[clang::lifetime_capture_by_this]]) { this->value = std::move(v); }
};

// By const reference: the annotation now claims the promise keeps the caller's object.
template <class T>
struct ByReference : PromiseBase<T> {
    void return_value(const T& v [[clang::lifetime_capture_by_this]]) { this->value = v; }
};

constexpr auto* kText = "an owned string, copied into the promise";
constexpr int kAnswer = 1;

Task<ByValue<int>> number_by_value() {
    int local = kAnswer;
    co_return local;
}

Task<ByValue<std::string>> text_by_value() {
    std::string local = kText;
    co_return local;
}

Task<ByReference<int>> number_by_reference() {
    int local = kAnswer;
    co_return local;  // warns, although an int is copied
}

Task<ByReference<std::string>> text_by_reference() {
    std::string local = kText;
    co_return local;  // warns, although the string is copied
}

}  // namespace

int main() {
    std::printf("%d\n", number_by_value().get());
    std::printf("%s\n", text_by_value().get().c_str());
    std::printf("%d\n", number_by_reference().get());
    std::printf("%s\n", text_by_reference().get().c_str());
}
