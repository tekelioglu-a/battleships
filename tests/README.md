# Tests

Both standard C++ test executables work with no Qt or display server.
All checks remain enabled in Release even when NDEBUG is defined.

## stage03_core — placement regression

`battleships_core_tests` retains the complete Stage 3 test suite unchanged:

- Coordinate and fleet type validity.
- Exhaustive ship geometry and boundary checks.
- Empty board, rejected placements, overlaps and atomic failures.
- Full fleet, touching ships, occupancy snapshots, copies and reset.

## stage04_rules — game engine

`battleships_rules_tests` adds six groups:

1. Board shots, repeated/outside shots, damage, sinking, targeting view,
   surviving count, touching ships and reset.
2. Deployment validity, phase gates, start conditions and human first turn.
3. Accepted or rejected turns, chronological history, post-sinking repeat
   rejection and reset during an unfinished battle.
4. Hidden-information equivalence of two different layouts and no ordinary
   hit identity disclosure.
5. Human and computer victories, the 199-shot maximum-length legal game,
   game-over lockout and final reveal.
6. 64 seeded shuffled fixture games with an independent geometry/damage
   oracle predicting each outcome and winner.

The simulations exercise rules only: they are not actual AI strategies
or evidence that one difficulty is superior. Different standard libraries
may produce different std::shuffle orders and assertion totals.

## stage02_smoke — retained GUI regression

When BATTLESHIPS_BUILD_GUI is ON, CTest registers the Stage 2 executable's
`--smoke-test` mode. It starts the Qt GUI on the offscreen platform, checks
the window and menus and triggers the Exit action.

## Execution

```sh
ctest --test-dir build-debug --output-on-failure
ctest --test-dir build-release --output-on-failure
```

For multi-config generators, use `-C Debug` or `-C Release`.
See README.md for full, core-only and direct GCC builds and
docs/stage04-verification.md for actual test outcomes.
