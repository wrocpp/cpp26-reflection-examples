// verify: ce-only
// Build: g++ -std=c++23 -O2 -fno-ipa-icf missed_by_clang.cpp
//
// Six read() calls that overflow a 10-byte buffer and that Clang trunk does not
// report. GCC 16.2 reports all six with the line above and two of them at -O0.
// -fno-ipa-icf stops GCC from folding identical functions, which would hide
// some of its own warnings.
// Nothing calls these functions, so the program prints one line and exits 0.

#include <cstddef>
#include <cstdio>
#include <memory>
#include <span>
#include <unistd.h>
#include <vector>

namespace {
constexpr std::size_t kSize = 10;
constexpr std::size_t kWanted = 20;

long fill(int fd, char* dst) {
    return read(fd, dst, kWanted);
}
}  // namespace

struct Packet {
    char tag[kSize];
    int sequence;
};

long through_pointer(int fd) {
    char buf[kSize]{};
    char* alias = buf;
    return read(fd, alias, kWanted);
}

long into_heap(int fd) {
    auto buf = std::make_unique<char[]>(kSize);
    return read(fd, buf.get(), kWanted);
}

long into_member(int fd, Packet& packet) {
    return read(fd, packet.tag, sizeof packet);
}

long into_vector(int fd) {
    std::vector<char> buf(kSize);
    return read(fd, buf.data(), kWanted);
}

long into_span(int fd) {
    char buf[kSize]{};
    std::span<char> view{buf};
    return read(fd, view.data(), kWanted);
}

long through_parameter(int fd) {
    char buf[kSize]{};
    return fill(fd, buf);
}

int main() {
    std::puts("six overflowing calls compiled, none of them ran");
}
