# Sorting strings with std::sort when the input is chosen by someone else

Companion code for the wro.cpp post of 2027-01-10. The source of the problem is
<https://github.com/tczajka/slow-sort>.

Both programs count the bytes a comparator looks at. Nothing is timed. Each row
roughly doubles the input. All runs on Compiler Explorer, 2026-12-28.

## heapsort_bytes.cpp

`std::make_heap` plus `std::sort_heap` against `std::stable_sort`, on many
one-byte strings followed by two equal long ones. This isolates the heapsort
phase that `std::sort` falls back to.

GCC 16.2 (`g162`, `-std=c++26 -O2`), <https://godbolt.org/z/reE9fddje>:

```
algorithm      input comparisons  long-long   bytes seen
heapsort        6144       23547       2019      4156440
stable_sort     6144       13323          2        17417
heapsort       12288       51194       4064     16693274
stable_sort    12288       28683          2        36873
heapsort       24576      110585       8157     66924572
stable_sort    24576       61446          2        77828
heapsort       49152      237560      16346    268034078
stable_sort    49152      131085          2       163851
```

Clang 22.1 with libc++ (`clang2210`, `-std=c++26 -O2 -stdlib=libc++`),
<https://godbolt.org/z/6h3W1WGT7>. Clang trunk with libc++ printed the same table:

```
algorithm      input comparisons  long-long   bytes seen
heapsort        6144       26625       2048      4218881
stable_sort     6144       10778          1        12825
heapsort       12288       57345       4096     16830465
stable_sort    12288       22052          1        26147
heapsort       24576      122881       8192     67223553
stable_sort    24576       51230          1        59421
heapsort       49152      262145      16384    268681217
stable_sort    49152      104488          1       120871
```

## std_sort_order.cpp (libstdc++ only)

`std::sort` itself, on a crafted order and on the same strings shuffled with a
fixed seed. The crafted layout follows the technique in slow-sort and depends on
how libstdc++ picks pivots.

GCC 16.2 (`g162`, `-std=c++26 -O2`), <https://godbolt.org/z/nb3oM6dGo>.
GCC trunk printed the same crafted rows.

```
order       input comparisons  long-long   bytes seen
crafted      6236       70925       1510      3162294
shuffled     6236       17976          2        22304
crafted     12388      153474       3043     12615012
shuffled    12388       38993          2        47478
crafted     24684      330751       6112     50394653
shuffled    24684       85035          2       101666
crafted     49268      709764      12253    201451190
shuffled    49268      185160          2       218200
```

## Limits

- One input family, built to be bad. It says nothing about typical data.
- The short strings are all equal. That keeps the heapsort path on one edge of
  the heap, where the two long strings sit.
- No crafted `std::sort` order is given for libc++.
