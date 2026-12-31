# Tests

| File | What it does |
| --- | --- |
| [`test_board.cpp`](test_board.cpp) | Eleven tests that run the real `firmware.hex`, turn the knob, press the buttons and type commands |
| [`board.hpp`](board.hpp) | The simulated board, built on simavr |
| [`check.hpp`](check.hpp) | Counts the checks and prints the ones that fail |

```bash
make test
```

It takes under a minute. What each test covers is in [docs/testing.md](../docs/testing.md).
