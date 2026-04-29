# Baremetal Blinky on TM4C123 - Open-Source Toolchain

A minimal baremetal "blink the LED" project for the Texas Instruments TM4C123GH6PM (ARM Cortex-M4F) on the EK-TM4C123GXL LaunchPad, built with open-source tools and no vendor SDK.

Why start on this journey? I'm trying to switch from propreitary tools to a fully open source toolchain on baremetal embedded systems. Interesting points: a hand-written linker script places the vector table at flash address `0x00000000`, a hand-written startup file sets up the C runtime (copies `.data` from flash to RAM, zeroes `.bss`) before calling `main()`, and a hand-written Makefile drives the GCC toolchain and OpenOCD without any IDE in the loop.

## Hardware

- **Board:** Texas Instruments EK-TM4C123GXL LaunchPad
- **MCU:** TM4C123GH6PM (ARM Cortex-M4F, 80 MHz, 256 KB flash, 32 KB SRAM)
- **Debugger:** Onboard Stellaris ICDI (no external probe needed)
- **Cable:** USB-A to USB Micro-B (data + charge, not charge-only)

## Toolchain

| Tool | Version | Purpose |
|------|---------|---------|
| Arm GNU Toolchain | 15.2.Rel1 | `arm-none-eabi-gcc`, `gdb`, `objcopy`, `size` |
| GNU Make | 4.4.x | Build|
| OpenOCD | 0.12 | On-chip debugger / flash programmer |
| VSCode + Cortex-Debug | latest | Source-level debugging UI |

Host environment for development was Windows with Git Bash, but the project is portable to Linux and macOS with no source changes (only the install paths in setup differ).

## Project Structure

```
blinky/
├── tm4c123gh6pm.ld    # Linker script: memory layout and section placement
├── startup.c           # Vector table + reset handler + C runtime init
├── main.c              # Application: blink PF1 (red LED) using bare register writes
├── Makefile            # Build, flash, and debug-server targets
├── .gdbinit            # GDB session automation (auto-flash, break at main)
└── README.md
```

### `tm4c123gh6pm.ld`

Defines two memory regions matching the chip's actual memory map: 256 KB flash starting at `0x00000000`, 32 KB SRAM starting at `0x20000000`. Places the vector table (`.isr_vector`) at the very start of flash so the Cortex-M can find the initial stack pointer and reset vector on power-on, then `.text` (code), `.data` (initialized globals - load address in flash, runtime address in RAM), and `.bss` (uninitialized globals, lives in RAM only). Exports `_estack`, `_etext`, `_sdata`, `_edata`, `_sbss`, `_ebss` symbols that the startup code uses.

### `startup.c`

Implements the bare minimum needed to enter `main()` on a Cortex-M:

1. A vector table with the initial stack pointer in slot 0 and exception handler addresses in slots 1–15. All non-reset handlers are weak aliases to a default infinite-loop handler so they can be overridden anywhere in the codebase.
2. A reset handler that copies the `.data` section from its load address in flash to its runtime address in RAM, zeroes the `.bss` section, then calls `main()`.

The weak-alias pattern is how every embedded SDK lets you define real interrupt handlers in your own code without modifying the startup file.

### `main.c`

Configures GPIO Port F bit 1 (PF1, red component of the onboard RGB LED) as a digital output and toggles it in a busy-wait loop. Uses raw register addresses (`SYSCTL_RCGCGPIO` at `0x400FE608`, etc.) read from the TM4C123GH6PM datasheet (SPMS376) rather than vendor headers. This is deliberate: the goal is to make the relationship between datasheet, code, and hardware behavior fully visible.

### `Makefile`

Five targets: `all` (default, builds the ELF and binary), `flash` (programs the chip via OpenOCD and exits), `debug-server` (starts OpenOCD as a persistent GDB server on port 3333), `size` (prints text/data/bss sizes), `clean`. Compiler flags worth understanding:

- `-mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16` - target the Cortex-M4F with hardware single-precision FPU. Mismatched float-abi between code and libraries is a common, frustrating linker error.
- `-Og -g3` - optimize for debuggability, full debug info. Switch to `-O2` for release.
- `-ffreestanding -nostartfiles` - don't assume a hosted C runtime; we provide our own startup.
- `-ffunction-sections -fdata-sections` plus linker `--gc-sections` - let the linker strip unused functions from the final binary.
- `--specs=nano.specs` - link against newlib-nano, the size-optimized libc variant.

## Build, Flash, Debug

After installing the toolchain (see Setup below):

```bash
make             # Build blinky.elf and blinky.bin, print size
make flash       # Program the chip and run
make debug-server   # Start OpenOCD on port 3333; leave running in one terminal
make clean       # Remove build artifacts
```

For interactive debugging, with `make debug-server` running in one terminal, in another:

```bash
arm-none-eabi-gdb blinky.elf
```

The `.gdbinit` in the project directory automates the connect-flash-reset-break sequence. On first use, GDB will warn that auto-loading is declined; add the project's parent directory to `~/.gdbinit` as a safe path (see Gotchas below).

Once at the `(gdb)` prompt with the breakpoint armed at `main`, useful commands:

```
c              # continue execution; will hit the break at main
n              # step over (next source line, don't enter functions)
s              # step into
list           # show surrounding source lines
info registers # dump all ARM core registers
print/x <expr> # evaluate a C expression in hex (e.g., print/x SYSCTL_RCGCGPIO)
x/4xw 0x0      # examine memory: 4 hex words at address 0x0 (the vector table)
monitor halt   # send raw command to OpenOCD
```

## Setup

These steps assume Windows with Git Bash. Linux/macOS users substitute their package manager for the Windows installers.

### 1. Install the Arm GNU Toolchain

Download the Windows hosted `arm-none-eabi` installer from [developer.arm.com](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads). Install to a path with no spaces (e.g., `C:\arm-gnu-toolchain\15.2`) and check the "Add path to environment variable" option. Verify in a fresh shell:

```bash
arm-none-eabi-gcc --version
arm-none-eabi-gdb --version
```

### 2. Install GNU Make

The cleanest route on Windows is via winget:

```powershell
winget install ezwinports.make
```

### 3. Install OpenOCD

Use the [xpack-dev-tools OpenOCD release](https://github.com/xpack-dev-tools/openocd-xpack/releases) - well-packaged, includes the `scripts/` directory needed for board configs. Add `bin/` to your PATH.

### 4. Install Stellaris ICDI Drivers (Windows only)

Download from [TI's STELLARIS_ICDI_DRIVERS page](https://www.ti.com/tool/STELLARIS_ICDI_DRIVERS) (free TI account required). Plug in the LaunchPad (DEBUG port, top edge of board, switch in DEBUG position). In Device Manager, three "In-Circuit Debug Interface" entries appear with yellow warning marks; right-click each, Update Driver, point to the extracted driver folder.

After driver installation, verify OpenOCD can connect:

```bash
openocd -f board/ti/ek-tm4c123gxl.cfg
```

Look for `Cortex-M4 r0p1 processor detected` and `Listening on port 3333 for gdb connections`. If you see `LIBUSB_ERROR_ACCESS`, an OpenOCD instance is already running - kill it first.

### 5. VSCode (optional but recommended)

Install the **Cortex-Debug** extension by marus25 and the **Cortex-Debug: Device Support Pack - TI** for SVD-based peripheral inspection. In VSCode user settings:

```json
"cortex-debug.armToolchainPath": "C:/arm-gnu-toolchain/15.2/bin",
"cortex-debug.openocdPath": "C:/path/to/openocd/bin/openocd.exe"
```

Avoid the TI Embedded Debug extension pack - it's a fork of Cortex-Debug with TI-specific opinions; vanilla Cortex-Debug is the portable choice that works for ST, Nordic, NXP, and TI parts identically.

## Gotchas

A collection of things that cost real time during initial bring-up. Documented here so the next person (or future self) doesn't repeat them.

**The TM4C123 LaunchPad doesn't expose SRST.** OpenOCD will print `Error: SRST error` on every reset attempt because the System Reset signal isn't wired through the ICDI debugger - only the physical RESET button drives it. The error is harmless; OpenOCD falls back to a software reset via the SYSRESETREQ bit in NVIC_AIRCR. If `monitor reset halt` fails to actually reset the chip, use `monitor halt` followed by `monitor program <elf> verify` followed by `monitor reset` instead. This sequence is what the project's `.gdbinit` automates.

**HardFault loop vs. bricked chip - they look identical at first.** When OpenOCD reports `current mode: Handler HardFault` after halting, the chip isn't broken; it's stuck inside the HardFault exception handler from prior code that crashed. The bottom 9 bits of `xPSR` (the IPSR field) tell you the active exception number - `0x003` is HardFault. Recovery is just reflashing with working code. Don't reach for power-cycle recovery procedures until you've ruled out HardFault.

**OpenOCD allows only one instance at a time per debug adapter.** `LIBUSB_ERROR_ACCESS` means another OpenOCD process has the USB device claimed. Kill it (`ps -W | grep openocd` then `taskkill //PID <pid> //F` in Git Bash) before starting a new one. In particular, don't run `make flash` while `make debug-server` is active - instead, do the flash through the running GDB session with `monitor program <elf> verify`.

**GDB's auto-load safe path is path-format-sensitive on Windows.** Forward-slash paths (`/c/Users/.../embedded`) and backslash paths (`C:\Users\...\embedded`) are not interchangeable; whitelist whichever format GDB shows in its warning message. A trailing backslash in a `add-auto-load-safe-path` entry gets interpreted as line continuation - omit it.

**The chip's USB connector is Micro-B, not Mini-B or USB-C.** Make sure the cable is a data cable (the cheap charge-only ones will let the board power up but never enumerate the ICDI device).

**`make` on Windows requires real tab characters in recipe lines.** Copy-pasting Makefiles from web sources or chat interfaces often converts tabs to spaces silently, producing the cryptic `missing separator` error. VSCode preserves tabs correctly if the file is named `Makefile` exactly.

## What's Next

Roadmap for building this into a serious embedded skill set, in the order I plan to tackle it:

1. **Header file refactor.** Replace raw register addresses with named macros in a self-written `tm4c123gh6pm.h`. Forces familiarity with the datasheet's register map structure.
2. **GPIO inputs and SysTick.** Read the user buttons (PF0, PF4 - note PF0 is locked at reset and requires unlocking via GPIOLOCK + GPIOCR), then replace the busy-wait `delay()` with a SysTick interrupt-driven timing system. Gateway to interrupts, NVIC configuration, and the importance of `volatile`.
3. **UART output via the Stellaris Virtual COM Port.** Implement `printf`-style debugging - the most useful tool in embedded development.
4. **Peripherals:** ADC, I2C, SPI, PWM. Each is a standalone mini-project.
5. **FreeRTOS port.** Tasks, queues, semaphores on real hardware.
6. **Custom PCB** with the bare TM4C123 chip on a board of my own design.

## References

- Joseph Yiu, *The Definitive Guide to ARM Cortex-M3 and Cortex-M4 Processors* (3rd ed.) - chapters 7 (vector table), 10 (startup sequence), 4 (Thumb-2 ISA).
- Jonathan Valvano, *Embedded Systems: Introduction to ARM Cortex-M Microcontrollers* (Vol. 1) - chapter 4 for startup and memory model, chapter on GPIO for Port F specifics.
- Texas Instruments, *TM4C123GH6PM Datasheet* (SPMS376) - the authoritative source for register addresses and bit definitions.
- Texas Instruments, *EK-TM4C123GXL User Guide* (SPMU296) - board-level documentation.
- ARM, *Cortex-M4 Devices Generic User Guide* (DUI 0553) - core architecture reference for exception handling, NVIC, SysTick.
- Claude code and Gemini code helped with the writing of thie docucment, a lot of the troubleshooting, and generating the actual code.

## License

MIT