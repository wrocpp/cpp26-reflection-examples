// verify: ce-only
// Build: clang++ -std=c++23 -O0 nine_calls.cpp
//
// Nine <unistd.h> calls, each asking for 20 bytes with a 10-byte buffer.
// The point is the compiler output: Clang trunk warns on all nine lines.
// Nothing calls these functions, so the program prints one line and exits 0.
// Limits: Linux (pread64 and pwrite64 are glibc names). Nothing here runs the
// overflows.

#include <cstddef>
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>

namespace {
constexpr std::size_t kSize = 10;
constexpr std::size_t kWanted = 20;
constexpr off_t kOffset = 0;
constexpr const char* kLink = "/proc/self/exe";
}  // namespace

long call_read(int fd) {
    char buf[kSize]{};
    return read(fd, buf, kWanted);
}

long call_pread(int fd) {
    char buf[kSize]{};
    return pread(fd, buf, kWanted, kOffset);
}

long call_pread64(int fd) {
    char buf[kSize]{};
    return pread64(fd, buf, kWanted, kOffset);
}

long call_readlink() {
    char buf[kSize]{};
    return readlink(kLink, buf, kWanted);
}

long call_readlinkat() {
    char buf[kSize]{};
    return readlinkat(AT_FDCWD, kLink, buf, kWanted);
}

char* call_getcwd() {
    static char buf[kSize]{};
    return getcwd(buf, kWanted);
}

long call_write(int fd) {
    const char buf[kSize]{};
    return write(fd, buf, kWanted);
}

long call_pwrite(int fd) {
    const char buf[kSize]{};
    return pwrite(fd, buf, kWanted, kOffset);
}

long call_pwrite64(int fd) {
    const char buf[kSize]{};
    return pwrite64(fd, buf, kWanted, kOffset);
}

int main() {
    std::puts("nine wrong sizes compiled, none of them ran");
}
