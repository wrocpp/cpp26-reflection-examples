// verify: gcc-only
// Built with -fcontract-evaluation-semantic=enforce (see CMakeLists.txt).
#include "quantity.hpp"

int accept_in_strict_file(int quantity)
{
    return accept_quantity(quantity);
}
