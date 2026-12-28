# A vector does not promise a destruction order

The draft says a vector's destructor destroys every element and gives no order.
Scope guards that must close last-in first-out therefore depend on the library.

Post: https://wrocpp.github.io/posts/vector-element-destruction-order/ (scheduled for 6 January 2027)

| file | what it shows |
|---|---|
| `examples/lifo_scopes.cpp` | guards in a `std::vector` leave `top` dangling after an early return; a wrapper that pops from the back does not |
| `examples/destruction_order.cpp` | the order each operation destroys three elements in |

## Observed on 28 December 2026 (Compiler Explorer)

`lifo_scopes.cpp`, `std::vector<Scope>` line:

| compiler | options | top after the return | link |
|---|---|---|---|
| GCC 16.2 (`g162`) | `-std=c++26 -O1` | a destroyed frame | https://godbolt.org/z/6eaPjz4jK |
| Clang 22.1 (`clang2210`) | `-std=c++26 -O1 -stdlib=libc++` | empty | https://godbolt.org/z/9PW88W3x1 |
| Clang 22.1 (`clang2210`) | `-std=c++26 -O1` (libstdc++) | a destroyed frame | |
| MSVC 14.51 (`vcpp_v19_latest_x64`) | `/std:c++latest /EHsc /W4` | a destroyed frame | |
| GCC trunk (`gsnapshot`) | `-std=c++26 -O1` | a destroyed frame | |

The `LifoScopes` line prints `empty` on every row.

With the argument `read` under `-std=c++26 -O1 -g -fsanitize=address`:

- GCC 16.2: exit code 1 (https://godbolt.org/z/KPa991d9P), first lines:

  ```text
  ==2==ERROR: AddressSanitizer: heap-use-after-free on address 0x78e1d95e0058 ...
  READ of size 4 at 0x78e1d95e0058 thread T0
  ```

- Clang 22.1 with `-stdlib=libc++`: nothing to read, exit code 0

`destruction_order.cpp` (https://godbolt.org/z/qq74GesE8 is the GCC 16.2 run):

| operation | GCC 16.2 | Clang 22.1, libc++ | MSVC 14.51 |
|---|---|---|---|
| vector destructor | 1 2 3 | 3 2 1 | 1 2 3 |
| vector clear | 1 2 3 | 3 2 1 | 1 2 3 |
| vector pop_back loop | 3 2 1 | 3 2 1 | 3 2 1 |
| deque destructor | 1 2 3 | 1 2 3 | 3 2 1 |
| list destructor | 1 2 3 | 1 2 3 | 1 2 3 |
| std::array destructor | 3 2 1 | 3 2 1 | 3 2 1 |

These are observations of those versions, not guarantees.
