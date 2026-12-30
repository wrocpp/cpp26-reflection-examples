// verify: gcc-only
// Built into a shared library. It derives from Handler where the program's own
// translation unit cannot see it.
// Build: see CMakeLists.txt. Prints nothing itself.
// Limit: gsnapshot only for the program that links it with the new option.

#include "handler.hpp"

namespace {

constexpr int urgent_priority = 9;

struct UrgentHandler : Handler {
    int priority() const override { return urgent_priority; }
};

}  // namespace

const Handler& from_library()
{
    static const UrgentHandler urgent{};
    return urgent;
}
