# Security Policy

## Scope

This is firmware for a lab board. It has no network, no radio and no stored data. What matters here is a fault that could flood something or run a pump dry:

- A way for the pump to keep running above 80% when no test is on
- A pump test that never ends
- Input on the serial line that hangs the program or corrupts its memory
- A low tank that raises no alarm when nobody has silenced it
- A secret or a personal detail committed by accident

## Out of scope

The gaps already listed in [what a real tank would need](docs/design.md#what-a-real-tank-would-need), such as a broken sensor that reads as an empty tank. They are known and open to discuss in an issue. Fitting this firmware to a real tank as it stands is out of scope too.

## Reporting

Please do not open a public issue. Use [private reporting on GitHub](https://github.com/zaccesss/tank-level-monitor/security/advisories/new), email security@isaacadjei.me or use the [contact form](https://isaacadjei.me/contact). Say what happens, how to repeat it and what it could lead to.

The full policy is in [zaccesss/security-policy](https://github.com/zaccesss/security-policy) and on [my site](https://isaacadjei.me/security-policy). This file takes precedence where the two differ.
