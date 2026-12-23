// Included by main.cpp and strict.cpp, which are built with different contract
// evaluation semantics. noinline keeps the call out of line in a Release build.
[[gnu::noinline]] inline int accept_quantity(int quantity)
    pre(quantity > 0)
{
    return quantity;
}
