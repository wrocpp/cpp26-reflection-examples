# A model of the swipe that vanished

Companion to the wro.cpp post "The swipe that vanished" (CppReflectUI, episode 2, 21 December 2026). CppReflectUI is a
C++26 framework over LVGL, written by Filip Sajdak, who runs wro.cpp. This example uses neither. It is a model of one of
the faults in the post, and it is not the library's code.

The model has one page and one number, its x position. A slide has a range, from a start to an end, and a duration
proportional to the distance left. A page asked to slide while it stands outside the range of the new slide gets a
duration of 0 and stays where it is. The fixed version starts such a page at the start of the new slide.

There are four slides: in from the right, in from the left, out to the left and out to the right. A page cut during a
slide and asked back with the slide that turns it round stands within that slide's range, so a hand-written test of that
passes in the broken version too, and the program asserts it at compile time for every moment of the cut. The fault
needs a page cut during one slide and asked for another that does not reverse it.

- `examples/swipe_model.cpp`: a seeded random walk of 200 rounds. Each round asks the page for one of the four slides
  four times, at random moments of a slide, then asks it to come in once more and waits. A page that does not stand at 0
  then is a finding. The program runs the broken version and the fixed version over the same walk.
  - Compiler Explorer, run (g162, `-std=c++26`): https://godbolt.org/z/nYKfEbqGh

The example contains no macros. The default build exits 0 when the broken version is caught and the fixed one passes.

All Compiler Explorer results were taken on 2026-12-19. The link was checked byte for byte against the file with
`https://godbolt.org/api/shortlinkinfo/nYKfEbqGh`.

## Output

`g++ -std=c++26 swipe_model.cpp`, on g162 (GCC 16.2) and gsnapshot (GCC trunk); also on g162 with
`-Wall -Wextra -Wpedantic` (no warnings):

```text
broken page left at x=-287 in round 4 of 200
fixed  page at 0 after every one of 200 rounds
```

## Limits

- The round number and the position belong to this model and its generator. The library's own random-walk test is a
  different program and found its page in another round.
- The model's slides move at an even speed, in integer steps. The library's transitions are LVGL animations.
- Both walks are evaluated at compile time (`constexpr`); the program only prints their results.
- A cut page can be put right by a later request that reverses it, so the walk only reports a page that is still away
  from 0 at the end of a round.
- Only GCC was run for the table above. Clang 22.1 (`clang2210`) rejects the file: it does not accept the two `constexpr`
  walks as constant expressions. The cause was not investigated.
