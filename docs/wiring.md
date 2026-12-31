# Wiring

![Circuit diagram: the ATmega164P with a potentiometer on PA2, two buttons with 91k pull-ups, two LEDs with 1k resistors, a seven segment display on port C, the serial pins and a 20 MHz crystal](../images/circuit.webp)

These are the parts of the lab board that the design uses.

| Pin | Part | Notes |
| --- | --- | --- |
| PA2 (ADC2) | Level sensor | A 4.7k potentiometer between 5 V and ground. 0 V is empty and 5 V is full |
| PD2 (INT0) | SW1, pump test | To ground, with a 91k pull-up |
| PD3 (INT1) | SW2, alarm off | To ground, with a 91k pull-up |
| PD5 (OC1A) | Yellow LED, the pump | Through 1k to ground |
| PB3 | Red LED, the alarm | Through 1k to ground |
| PC0 to PC6 | Display segments A to G | Common cathode, 1k for each segment |
| PD0, PD1 | Serial in and out | 9600 baud, 8 data bits, no parity, 1 stop bit |
| XTAL1, XTAL2 | 20 MHz crystal | 22 pF from each side to ground |
| AVCC | 5 V | Through 110 Ω with 100 nF to ground. The level is measured against this pin |

> [!NOTE]
> The chip's own pull-ups are off because the board has its own. Without those two resistors a button pin floats and presses itself.

## The serial link

The pins are 5 V logic. Use a USB to serial adapter that works at 5 V and cross the wires: its transmit pin goes to PD0 and its receive pin to PD1. Join the grounds. Never connect the pins to a real RS-232 port, which uses much higher voltages.

The real speed is 9615 baud because the chip can only divide its clock by whole numbers. That is 0.16% fast, which serial links put up with easily.

## Setting up a new chip

The chip keeps its basic settings in fuses, which `make flash` does not touch. Two of them matter here. The lab board's chip already ran from its crystal so I never had to change them. The low fuse below is the one [MightyCore](https://github.com/MCUdude/MightyCore) uses for this chip at 20 MHz. The high fuse is the factory value with JTAG switched off. I have not tried either on a new chip.

| Setting | On a new chip | What goes wrong | What it needs |
| --- | --- | --- | --- |
| Clock | The internal one at 1 MHz | Everything runs 20 times too slowly and the serial line is unreadable | The 20 MHz crystal: low fuse `0xF7` |
| JTAG | On | It holds PC2 to PC5, which are segments C to F of the display | Off: high fuse `0xD9` |

> [!CAUTION]
> Fit the crystal before changing the low fuse. A chip told to use a crystal that is not there stops answering the programmer. Read the current values first and check yours against the [datasheet](https://www.microchip.com/en-us/product/ATmega164P).

```bash
avrdude -c usbasp -p m164p -U lfuse:r:-:h -U hfuse:r:-:h           # read them
avrdude -c usbasp -p m164p -U lfuse:w:0xF7:m -U hfuse:w:0xD9:m     # set them
```

Put your own programmer in place of `usbasp`.

## A real pump

An output pin can light an LED and that is all. A motor needs a transistor to switch it, a diode across it and its own supply. At 78 kHz the transistor also has to switch quickly. A slower signal would suit most pumps better. None of this has been built.
