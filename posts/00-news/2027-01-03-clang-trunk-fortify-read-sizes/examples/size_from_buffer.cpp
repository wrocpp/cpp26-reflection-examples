// verify: ce-only
// Build: g++ -std=c++23 -O1 -g -fsanitize=address size_from_buffer.cpp
//
// ./a.out       reads through read_into(), which takes the size from the span:
//               prints "got 10 bytes into a 10-byte buffer", exit 0.
// ./a.out 20    passes a count known only at run time. No compiler warns.
//               AddressSanitizer stops it with stack-buffer-overflow.
//               Without the sanitizer this is undefined behaviour.

#include <array>
#include <charconv>
#include <cstddef>
#include <cstdio>
#include <optional>
#include <span>
#include <string_view>
#include <unistd.h>

namespace {
constexpr std::size_t kSize = 10;
constexpr std::size_t kPipeEnds = 2;  // read end, then write end
constexpr std::string_view kPayload = "abcdefghijklmnopqrst";

[[nodiscard]] ssize_t read_into(int fd, std::span<char> dst) {
    return read(fd, dst.data(), dst.size());
}

[[nodiscard]] std::optional<std::size_t> parse_count(std::string_view text) {
    std::size_t value{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size()) {
        return std::nullopt;
    }
    return value;
}
}  // namespace

int main(int argc, char** argv) {
    int ends[kPipeEnds]{};
    if (pipe(ends) != 0) {
        return 1;
    }
    if (write(ends[1], kPayload.data(), kPayload.size()) != static_cast<ssize_t>(kPayload.size())) {
        return 1;
    }

    std::array<char, kSize> buf{};
    ssize_t got{};
    if (argc > 1) {
        const auto wanted = parse_count(argv[1]);
        if (!wanted) {
            return 1;
        }
        got = read(ends[0], buf.data(), *wanted);  // the unchecked count
    } else {
        got = read_into(ends[0], buf);
    }
    std::printf("got %zd bytes into a %zu-byte buffer\n", got, buf.size());
}
