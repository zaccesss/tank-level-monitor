# Testing

Each value was worked out first, then checked in simulation and then measured on the bench. The same program ran in all of them. The comments in `src/main.c` were rewritten afterwards and the compiled file is still the same, byte for byte.

## On the board

![The board on the bench beside the oscilloscope that measured it](../images/bench.webp)

| Test | Should be | Simulated | Measured on the board |
| --- | --- | --- | --- |
| Tank at 64% | 320 L and a 6 | 320 L and a 6 | 320 L and a 6 |
| Empty and full | 0 L and 500 L | 500 L at full | 0 L and 500 L |
| Level falling | Pump starts at 19% | Starts at 19% | Off at 20%, on at 19% |
| Level rising | Pump stops at 81% | Stops at 81% | On at 80%, off at 81% |
| Pump signal | 78.125 kHz | 12.8 µs a cycle | 78.12 kHz |
| Alarm | 2 Hz | 500.00 ms a cycle | 2.000 Hz, on for 49.91% |
| Pump test | 5 to 5.25 s | 5.000 s | 5.010 s |
| Status line | Every 2 s | Every 2.000 s | 2.001 s on average over 23 gaps |
| A button that bounces | One test | One test | One pulse for every press |
| `T` during a test | Ignored | Ignored | Ignored |
| An unknown letter | Echoed only | Echoed only | Echoed only |

> [!NOTE]
> A second press of SW1 during a pump test is ignored in simulation. I did not manage to confirm that one on the board.

## Pump speed

The timer counts in 256 steps so it can only land near the speed it is asked for. "Calculated" is what the nearest step gives: (OCR1A + 1) / 256.

| Tank level | OCR1A | Calculated | Measured |
| --- | --- | --- | --- |
| 4% | 244 | 95.70% | 95.61% |
| 5% | 242 | 94.92% | 94.99% |
| 6% | 239 | 93.75% | 93.75% |
| 9% | 232 | 91.02% | 90.62% |
| 10% | 229 | 89.84% | 90.01% |
| 13% | 221 | 86.72% | 86.88% |
| 19% | 206 | 80.86% | 80.62% |
| 20% | 204 | 80.08% | 80.00% |
| 21% | 201 | 78.91% | 79.37% |
| 50% | 127 | 50.00% | 49.99% |
| 79% | 53 | 21.09% | 21.09% |
| 80% | 51 | 20.31% | 20.39% |

![Graph of pump speed against tank level. The ideal line, the calculation, the simulation and the board lie on top of each other](../images/duty-chart.webp)

## In simulation

`make test` loads `build/firmware.hex` into [simavr](https://github.com/buserror/simavr), a simulated ATmega164P. [`tests/test_board.cpp`](../tests/test_board.cpp) turns the knob, presses the buttons, types the commands and reads what comes out. It makes 458 checks and runs on every push.

| Requirement | Test |
| --- | --- |
| The first reading is right before the first tick | `starts_with_everything_right` |
| Litres, percentage, digit and pump speed at every level from 0% to 100% | `every_percent_is_right` |
| On below 20%, off above 80% and no change in between | `pump_remembers_between_20_and_80` |
| The alarm flashes at 2 Hz below 10% and not at 10% | `alarm_flashes_twice_a_second` |
| Silenced means silent until the tank is back at 10% | `alarm_stays_silent_until_the_tank_is_safe` |
| Silencing with no alarm does not hide the next one | `silence_with_no_alarm_does_nothing` |
| A pump test lasts at least five seconds, wherever the press lands | `pump_test_lasts_five_seconds` |
| After a test the pump goes back to what the level asks for | `pump_test_hands_back_to_the_level` |
| Bounce and second presses do not stretch a test | `bounce_and_second_presses_do_not_stretch_it` |
| `T`, `?`, unknown letters and the end of a line | `pc_commands` |
| A status line every two seconds | `status_every_two_seconds` |

I put seven faults into the program on purpose, one at a time, to check that the tests notice. All seven were caught.

The simulator does not model a real button, electrical noise or the JTAG port described in [wiring.md](wiring.md#setting-up-a-new-chip). Those need the board.

A separate scripted run, drawn as four graphs over the same 26 seconds:

![Four graphs: the tank level in steps, the pump speed following it, the red alarm flashing below 10% and the display digit](../images/simulated-run.webp)

I also ran it in Proteus, which shows the schematic, the display and the serial line together. That recording is [`videos/simulation.mp4`](../videos/simulation.mp4).
