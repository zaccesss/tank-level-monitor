# Firmware

One file, [`main.c`](main.c), written for an ATmega164P at 20 MHz with `avr-libc` and nothing else.

| Part | What is there |
| --- | --- |
| Top of the file | The tank size, the switching levels, the times and the pins, each with a name |
| Functions | Reading the level, driving the pump, the digit and the serial lines |
| `Control_Tick()` | Every 500 ms: reads the level and decides the pump, the alarm and the digit |
| `main()` | Sets up the chip, then handles buttons, commands and the 250 ms tick |
| End of the file | The four interrupts, which only count and raise flags |

For a different tank, change `Tank_Size_L`, `Pump_On_Below_Pct`, `Pump_Off_Above_Pct` and `Alarm_Below_Pct`. The tests expect the values that are there now so they need the same change.

`make` builds `build/firmware.hex`: 2,950 bytes of the chip's 16 KB. The reasons behind the code are in [docs/design.md](../docs/design.md).
