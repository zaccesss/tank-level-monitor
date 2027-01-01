# Tank Level Monitor

Firmware in C for an ATmega164P that watches a 500 litre water tank, runs the pump, raises an alarm when the tank is nearly empty and reports to a PC.

[![Tests](https://github.com/zaccesss/tank-level-monitor/actions/workflows/tests.yml/badge.svg)](https://github.com/zaccesss/tank-level-monitor/actions/workflows/tests.yml)
[![Release](https://img.shields.io/github/v/release/zaccesss/tank-level-monitor?label=release)](https://github.com/zaccesss/tank-level-monitor/releases/latest)
[![Licence: MIT](https://img.shields.io/badge/licence-MIT-green.svg)](LICENSE)
[![DOI](https://img.shields.io/badge/DOI-10.5281%2Fzenodo.25856763-blue.svg)](https://doi.org/10.5281/zenodo.25856763)

![The board with a 0 on its display, the red alarm LED lit and the yellow pump LED lit](images/cover.webp)

A tank level monitor sounds like a small job until the water sits exactly on the switching point. This one is a single C file with no libraries beyond the compiler's own and no delays anywhere. I measured it on an oscilloscope against what the code should give.

> [!IMPORTANT]
> It ran on a lab board with a knob in place of the level sensor and a yellow LED in place of the pump. It has never been near real water or a real pump. [What a real tank would need](docs/design.md#what-a-real-tank-would-need) is a list of its own.

## Watch it work

https://github.com/user-attachments/assets/79eee0f3-7e51-4b17-94ca-ae52e1d365d9

Three minutes on the bench, with my voice and captions. The [full quality file](videos/bench.mp4) is in the repo too.

## What it does

| Tank level | Pump | Alarm | Display |
| --- | --- | --- | --- |
| Below 10% | On and close to full speed | Red LED flashing twice a second | 0 |
| 10% to 19% | On | Off | 1 |
| 20% to 80% | Whatever it was already doing | Off | 2 to 8 |
| Above 80% | Off | Off | 8 or 9 |

- **Pump speed** is 100 minus the level. An empty tank fills quickly and a nearly full one gently.
- **SW1** runs the pump at full speed for five seconds as a test, then hands back to the level.
- **SW2** silences the alarm until the tank is back at 10%. After that it can sound again.
- **The PC** gets a line every two seconds. It can send `T` for a pump test or `?` for the status now.

```text
TANK L=300L (60%) PUMP=OFF
Command=T
TANK L=300L (60%) PUMP=ON
```

The pump has three states:

```mermaid
stateDiagram-v2
    [*] --> Off
    Off --> Running: below 20%
    Running --> Off: above 80%
    Off --> Test: SW1 or T
    Running --> Test: SW1 or T
    Test --> Off: 5 s, pump not needed
    Test --> Running: 5 s, pump needed
```

## Measured on the board

| | Should be | Measured |
| --- | --- | --- |
| Pump signal | 78.125 kHz | 78.12 kHz |
| Pump speed at half full | 50.00% | 49.99% |
| Alarm | 2 Hz | 2.000 Hz |
| Pump test | 5 to 5.25 s | 5.010 s |
| Status line | Every 2 s | 2.001 s on average |

| 5%, 50% and 80% full | The alarm |
| --- | --- |
| ![Three oscilloscope traces of the pump signal: high almost all the time, high for half of it and high only for short pulses](images/duty.webp) | ![An oscilloscope showing a slow square wave with a readout of 2.000 Hz](images/alarm-scope.webp) |

All twelve pump speeds and the full list of tests are in [docs/testing.md](docs/testing.md).

## Build and test

You need `make`, a C++17 compiler, `avr-gcc` with `avr-libc` and [simavr](https://github.com/buserror/simavr). No board is needed.

```bash
make          # builds build/firmware.hex
make test     # runs that file on a simulated ATmega164P
```

With a board and [avrdude](https://github.com/avrdudes/avrdude), name your programmer:

```bash
make flash PROG=usbasp
```

> [!WARNING]
> A new ATmega164P will not run this properly until two of its settings are changed. [Setting up a new chip](docs/wiring.md#setting-up-a-new-chip) says which and why.

## Documentation

| File | What it covers |
| --- | --- |
| [docs/design.md](docs/design.md) | How it decides, how it does everything at once and what a real tank would need |
| [docs/wiring.md](docs/wiring.md) | Every pin, the circuit, the serial link and a new chip |
| [docs/testing.md](docs/testing.md) | What was worked out, simulated and measured |
| [CHANGELOG.md](CHANGELOG.md) | What changed in each version |

## Contributing and support

Fixes, tests and wiring notes are welcome: see [CONTRIBUTING.md](CONTRIBUTING.md). [SUPPORT.md](SUPPORT.md) answers the common questions and says how to reach me. Everyone taking part follows the [code of conduct](CODE_OF_CONDUCT.md).

> [!IMPORTANT]
> Report a fault that could leave the pump running privately. [SECURITY.md](SECURITY.md) says how.

To cite this project, use "Cite this repository" on GitHub or [CITATION.cff](CITATION.cff).

## Licence

[MIT](LICENSE)
