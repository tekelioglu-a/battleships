# Tests

Stage 2 registers the executable's `--smoke-test` mode with CTest.
It starts the actual GUI with Qt's offscreen platform, checks the window
and both menus and uses the Exit action to close the window. The test
has a 15-second deadline.

```sh
ctest --test-dir build --output-on-failure
```

On a multi-config generator (such as Visual Studio), append `-C Debug`
or the chosen build configuration.

Future stages will add independent game-engine unit tests and integrated
GUI tests here. No game logic exists in Stage 2.
