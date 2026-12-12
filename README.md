# CH32V003 5-Pin 188 Display Driver

18 segments. 5 pins. 1 button. An 8-pin RISC-V chip drives a power-bank 188 display it was never supposed to drive.

> 🤖🤖 Two AIs and a human walk into a breadboard. Copilot writes the code, Muse reviews it, and the human debugs all 18 segments one blink at a time — including C3, which was backwards, and a button on the programming pin, which worked everywhere except the simulator. Somehow, it counts to 199. AI-generated, AI-reviewed, human-tested, squint-approved. 😅💡

![Breadboard prototype of the CH32V003 driving the 5-pin 188 LED display](images/breadboard.jpg)

## Features

- 0-199 decimal / 0-1FF hex ping-pong counter; each endpoint is displayed once per direction change.
- One button: single press reverses direction, double press switches decimal/hex, and a 1-second hold starts the segment test.
- SysTick ISR refreshes the display, leaving the main loop free for sensor collection.
- Mokxi simulation with a 52-LED discrete replica; runs in your browser with no hardware needed.
- SOP-8 CH32V003J4M6: five GPIOs drive the display; the button uses PD5, the shared PD1/SWIO pad.

## Try It in Your Browser

![Mokxi simulation of the CH32V003 driving the 5-pin 188 LED display](images/mokxi-simulation.png)

Open the [Mokxi project](https://mokxi.com/p/eB9xHY-Mu5x4FL7-?utm_source=share&utm_medium=link&ref=k8cKgYl73XfGRfQJ2AroM8rj7ApE3051nUX2GRMgrTi56CeWsmJdaj0), press the red button, and watch it count.

**Note:** The simulation omits the five 68 Ω series resistors used on real hardware. In Mokxi the display buses are net labels (PC4/PC2/PC1/PA1/PA2); a series resistor needs different net names on each side or the labels short it out, and at 68 Ω per side the simulated LEDs render too dim to read. The firmware and segment wiring are identical to the breadboard build — only the resistors are missing, and only in simulation. On real hardware, always use one 68 Ω resistor per display pin.

## Quick Start

### Wiring

| Connection | CH32V003 / component |
|---|---|
| Display PIN1 | PC4 |
| Display PIN2 | PC2 |
| Display PIN3 | PC1 |
| Display PIN4 | PA1 |
| Display PIN5 | PA2 |
| Current limiting | One 68 Ω resistor per display pin |
| Supply | 3.3 V |
| Button | PD5 to GND |

The firmware enables the button's internal pull-up. On the SOP-8 board, PD5 shares its physical pad with PD1/SWIO; see [The Button Trick](#the-button-trick) before programming.
The firmware uses the internal oscillator, leaving PA1 and PA2 available as display GPIOs.

Install the RISC-V toolchain and `libusb` (`minichlink` requires it). On macOS:

```sh
brew tap riscv-software-src/riscv
brew install riscv-tools libusb
```

WCH-LinkE connections:

| WCH-LinkE | CH32V003 |
|---|---|
| SWDIO | SWIO |
| GND | GND |
| 3V3 | VDD |

Build and flash the real SysTick firmware, or compile the simulator version:

```sh
make
make build
make build target=counter188_mokxi_polling
```

To flash a selected target, use `make target=counter188_systick` or `make target=counter188_mokxi_polling`.

## How It Works

The display scans in five phases at a 1 kHz tick, producing a 200 Hz full frame. In each phase one GPIO is driven high as the anode, active cathodes are driven low, and all other pins float. The counter ping-pongs between 0 and 199 in decimal or 0 and 1FF in hexadecimal, displaying each endpoint once per direction change.

The display has two full digits, a two-segment hundreds position, and K1/K2 direction icons. K1 blinks while counting up; K2 blinks while counting down.

![Front and rear views of the five-pin 188-style LED display](images/188-display.png)

![Five-pin 188 display dimensions and internal LED segment wiring](images/188-schematic.png)

The map below gives each segment's anode-to-cathode pair. Display PIN1-PIN5 connect to PC4, PC2, PC1, PA1, and PA2 respectively.

| Segment | Anode (display pin / net) | Cathode (display pin / net) |
|---|---|---|
| B1 (hundreds) | PIN3 / PC1 | PIN4 / PA1 |
| C1 (hundreds) | PIN2 / PC2 | PIN4 / PA1 |
| A2 (tens) | PIN2 / PC2 | PIN3 / PC1 |
| B2 (tens) | PIN3 / PC1 | PIN2 / PC2 |
| C2 (tens) | PIN4 / PA1 | PIN3 / PC1 |
| D2 (tens) | PIN4 / PA1 | PIN2 / PC2 |
| E2 (tens) | PIN5 / PA2 | PIN2 / PC2 |
| F2 (tens) | PIN5 / PA2 | PIN3 / PC1 |
| G2 (tens) | PIN5 / PA2 | PIN4 / PA1 |
| A3 (ones) | PIN1 / PC4 | PIN2 / PC2 |
| B3 (ones) | PIN2 / PC2 | PIN1 / PC4 |
| C3 (ones) | PIN1 / PC4 | PIN3 / PC1 |
| D3 (ones) | PIN3 / PC1 | PIN1 / PC4 |
| E3 (ones) | PIN1 / PC4 | PIN4 / PA1 |
| F3 (ones) | PIN4 / PA1 | PIN1 / PC4 |
| G3 (ones) | PIN5 / PA2 | PIN1 / PC4 |
| K1 (up icon) | PIN3 / PC1 | PIN5 / PA2 |
| K2 (down icon) | PIN2 / PC2 | PIN5 / PA2 |

The Mokxi replica uses three LEDs for each of the 16 numeral-segment positions and two LEDs for each icon, for 52 LEDs total. In Mokxi's LED symbol, the anode leg is on the flat/notch side.

## The Button Trick

On the SOP-8 CH32V003J4M6, PD1/SWIO, PD4, and PD5 are bonded to physical pin 8. The firmware configures the shared pad as a PD5 GPIO input with the internal pull-up; the PD1/PD4 alternate functions are left floating and unused. Release the button before programming so SWIO is not held low. In Mokxi, which models the CH32V003F4P6, PD5 is a separate plain GPIO pin, so the same firmware button code works in both.

In Mokxi, wire the button from PD5 to a GND symbol. A GND net label alone does not connect it; a physical wire is required. The breadboard prototype also uses one 68 Ω resistor per display pin.

| Button action | Result |
|---|---|
| Single press | Reverse direction after a 300 ms wait to distinguish a double press. |
| Double press | Toggle decimal/hexadecimal mode and restart from 0, counting upward. |
| Hold for 1 second | Start a repeating segment test, showing each segment for 500 ms. Hold again to exit and resume the saved count and direction. |

## Firmware and Programming

- **SysTick (`counter188_systick.c`)** is the real-hardware firmware. Its SysTick ISR refreshes the display while the main loop handles button gestures and remains available for sensor collection.
- **Mokxi polling (`counter188_mokxi_polling.c`)** is for simulation. Mokxi has no PFIC interrupt controller, so this version polls the display phases instead.

Use lowercase `target` to select a Make target; uppercase `TARGET` is also supported. `make menu` opens the interactive terminal picker for building, flashing, or cleaning either target. `make clean` removes generated outputs for both.

Use the WCH-LinkE in RISC-V mode. If its blue LED is always on, hold the Modes key while plugging it into USB to switch modes. The bundled `tools/minichlink` uploads firmware. If a later upload fails because the shared PD1/PD4/PD5 pad interferes with SWIO, run `./tools/minichlink -u` to clear code flash (unbrick), then upload again.

## The Story

Copilot once wired segment C3 backwards with the confidence of a tiny robot that had never met an LED. The human debugged all 18 segments, one blink at a time. We made a 52-LED Mokxi replica so both human and AI could double-check their work. AI-generated, human-tested, squint-approved.

This project pays tribute to [CH32V003-Tristate-Multiplexing-LED](https://github.com/limingjie/CH32V003-Tristate-Multiplexing-LED), where six GPIOs drove a 5x6 LED matrix. Same Charlieplexing trick, new victim: a power-bank 188 display on five pins.

## References and License

- [Charlieplexing - Wikipedia](https://en.wikipedia.org/wiki/Charlieplexing)
- [CH32V003 Development Guide](https://github.com/limingjie/WCH-MCU-Pinouts/blob/main/MCU/CH32V/README.md)
- [EEVblog forum search for the 5-pin 188 display discussion](https://www.eevblog.com/forum/search/?q=188+display)
- [ch32v003fun by CNLohr](https://github.com/cnlohr/ch32fun), vendored with its upstream MIT license in `ch32v003fun/LICENSE`.

This project is released under the MIT License in [`LICENSE`](LICENSE).
