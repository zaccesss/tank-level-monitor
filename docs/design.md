# Design

Everything is in [`src/main.c`](../src/main.c). The numbers the tank needs are at the top of the file, each with a name.

## Two levels and a memory

With one switching point the pump would flick on and off all day. Water moves and a sensor is never perfectly still. Two points fix that. Below 20% the pump starts and above 80% it stops. In between, the code does nothing at all so the pump keeps its last state.

The alarm has a memory too. Silencing it sets a flag that only a level of 10% or more clears. It stays quiet while the tank is low and is ready for the next time.

```mermaid
stateDiagram-v2
    [*] --> Normal
    Normal --> Alarm: below 10%
    Alarm --> Normal: back at 10%
    Alarm --> Silenced: SW2
    Silenced --> Normal: back at 10%
```

## Nothing waits

A single delay would freeze the alarm, the buttons and the serial link together. There are none. Four short interrupts only count and raise flags. The main loop does the work.

```mermaid
flowchart LR
    T0[Timer0<br/>every 400 µs] -->|flag every 250 ms| M[Main loop]
    S1[SW1] -->|pump test| M
    S2[SW2] -->|silence| M
    RX[Character from the PC] -->|command| M
    M --> P[Pump]
    M --> A[Alarm]
    M --> D[Display]
    M --> TX[Status line]
```

| Every | What happens | How it is counted |
| --- | --- | --- |
| 400 µs | The beat behind every other time | 125 counts of 3.2 µs |
| 20 ms | A button counts again after a press | 50 beats |
| 250 ms | The alarm changes and the pump test counts down | 625 beats |
| 500 ms | The level is read, then the pump, alarm and display are set | 2 quarters of a second |
| 2 s | A status line goes to the PC | 4 readings |

The level is only read every half second so the pump can be that late to react.

## One owner for every pin and timer

Most strange faults on a small chip come from two jobs sharing one piece of hardware. Timer1 makes the pump signal and nothing else. Timer0 makes every other time and its own output pins are off. No port is shared between the display and anything else.

## Zero is not off

The pump signal is 8 bit fast PWM at 20 MHz / 256 = 78.125 kHz. Setting that timer to 0 still lets one count through on every cycle: a tiny spike, 78,125 times a second. To switch the pump off, `Set_Pump_Output()` takes the pin away from the timer and holds it low.

## Sums that do not fit

The sensor reads 0 to 1023. A full reading times 500 litres is 511,500 and a whole number on this chip holds 65,535 at most. Done in 16 bits the answer goes wrong above 13% full and still looks normal. Both sums are done in 32 bits, with half the divisor added first so they round to the nearest whole number.

## Buttons that bounce

The first edge of a press counts and the next 20 ms are ignored. That is not enough by itself: a button held for a moment bounces again when it is let go, which looked like a second press and started the pump test again. A test that is already running can no longer be restarted.

The test counts 21 quarters of a second and not 20. A press can land just before a tick, which makes the first one count for almost nothing. With 21 the test is never shorter than five seconds.

## Every character gets an answer

An unknown letter does nothing. To the person typing, that looks exactly like a broken cable. So each printable character comes back as `Command=x` and only `T` and `?` do anything more.

## What a real tank would need

- **A real level sensor**, checked against measured volumes. A knob never splashes, drifts or comes unplugged.
- **A check for a broken sensor.** A loose wire can read as an empty tank and start the pump.
- **A limit on how long the pump may run.** A leak could keep it going for ever.
- **A watchdog** to restart the chip if the program ever hangs.
- **A real 12 V pump**, switched by a transistor with a diode across the motor for the voltage kick when it stops.
- **A sealed case and a buzzer.** A red light only helps someone who is looking at it.
- **Levels kept in EEPROM** so they can be changed from the PC and survive a power cut.
