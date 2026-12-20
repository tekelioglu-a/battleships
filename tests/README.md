# Tests

## Stage 3 — core model

The standard C++ executable `battleships_core_tests` has five test groups:

- Coordinate and fleet type validity.
- Exhaustive ship geometry for all types, orientations and nearby coordinates.
- Empty board and rejected placements (including extreme integers).
- Exhaustive collision checks against an existing ship and atomic failures.
- Full fleet, touching ships, snapshot inspection, value copies and reset.

Every expectation remains active in Release even when NDEBUG is defined.
No Qt headers, libraries, GUI or display are needed.

## Stage 2 — retained GUI smoke test

When BATTLESHIPS_BUILD_GUI is ON, CTest also registers the original
executable's `--smoke-test` mode. It starts the actual GUI on Qt's offscreen
platform, checks the window and menus and triggers the Exit action.

For a configured build directory:

```sh
ctest --test-dir build-debug --output-on-failure
ctest --test-dir build-release --output-on-failure
```

For multi-config generators, append `-C Debug` or `-C Release`. Refer to
README.md for core-only and direct GCC build procedures. Actual verification
is recorded in docs/stage03-verification.md.
