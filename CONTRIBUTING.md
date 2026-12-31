# Contributing

Thanks for looking at this project. Corrections, clearer wiring notes, tests for a case I missed and fixes to the firmware are all welcome. For anything larger, open an issue first so we can agree on it before you spend time on it.

## Set up

You need `make`, a C++17 compiler, `avr-gcc` with `avr-libc` and [simavr](https://github.com/buserror/simavr). No board is needed.

```bash
git clone https://github.com/zaccesss/tank-level-monitor.git
cd tank-level-monitor
make
make test
```

The bench video makes the first download about 30 MB.

## Where things go

| Path | What belongs there |
| --- | --- |
| `src/main.c` | The whole program |
| `tests/test_board.cpp` | One function for each thing the board must do |
| `tests/board.hpp` | The simulated board: its knob, buttons, LEDs, display and serial line |
| `docs/` | Why it works the way it does, how to wire it and what was measured |

## What must stay true

- Nothing in the main loop waits for time to pass. Every time is counted from Timer0.
- Timer1 makes the pump signal and does nothing else.
- Off means the pin is held low and not a speed of 0.
- A pump test always ends and hands back to the level.

> [!IMPORTANT]
> A change to what the pump or the alarm does needs a test in the same pull request.

Values in [docs/testing.md](docs/testing.md) under "Measured" came from an oscilloscope. Please add your own beside them with the board you used and leave the existing ones as they are.

## Branches and commits

Branch from `main` with a short prefix, such as `feat/pump-time-limit`, `fix/sensor-rounding` or `docs/usb-serial-wiring`.

Commit subjects take the form `type: what it does`, in 72 characters or fewer:

```text
feat: stop the pump after ten minutes
fix: round the level to the nearest litre
docs: show the USB serial adapter
```

## Before you open a pull request

- `make` finishes without a warning. Warnings are errors here.
- `make test` passes.
- The files in `docs/` still match what the firmware does.
- The change has a line in [CHANGELOG.md](CHANGELOG.md) under `Unreleased`.

If you tried it on a real board, say which one and what you saw.

## Using AI

AI tools are welcome within my [AI policy](https://github.com/zaccesss/ai-policy), also [on my site](https://isaacadjei.me/ai-policy). **Every pull request must say how AI was used, even when the answer is None.** Write your own issue and pull request titles and descriptions, understand everything you submit and test it before you open it.

## The full guide

> [!NOTE]
> My general guide is in [zaccesss/contribute](https://github.com/zaccesss/contribute) and on [my site](https://isaacadjei.me/contribute). This file takes precedence where the two differ. Everyone taking part follows the [code of conduct](CODE_OF_CONDUCT.md).
