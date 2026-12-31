# Support

## Common questions

- **Everything runs far too slowly or the serial line is unreadable:** the chip is still on its internal clock. See [setting up a new chip](docs/wiring.md#setting-up-a-new-chip).
- **Some display segments never light:** JTAG is still on and holds four of the pins. The same section covers it.
- **The buttons press themselves:** each one needs a pull-up resistor on the board. The chip's own are off.
- **Nothing happens when I type:** every printable character should come back as `Command=x`. If it does not, check that transmit and receive are crossed, the grounds are joined and the terminal is set to 9600 baud.
- **The pump does not start at 50%:** that is on purpose. Between 20% and 80% it keeps doing what it was doing. Take the level below 20% first.
- **`make test` cannot find simavr:** install it with `brew install simavr` on a Mac. On Debian or Ubuntu the packages are `libsimavr-dev` and `libelf-dev`.

## Asking

- **A fault in the firmware or the notes:** [open an issue](https://github.com/zaccesss/tank-level-monitor/issues/new/choose) and pick the form that fits.
- **A question about building it:** email [eng@isaacadjei.me](mailto:eng@isaacadjei.me).
- **Anything else:** use [my contact page](https://isaacadjei.me/contact).

> [!IMPORTANT]
> For a fault that could leave the pump running, follow [SECURITY.md](SECURITY.md) and do not post it publicly.
