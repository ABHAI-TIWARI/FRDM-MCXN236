# FRDM-MCXN236 bare-metal bring-up

A complete first exercise for Abhai's **FRDM-MCXN236 Board Bringup** project:
custom startup assembly, a full vector table, a linker script, register-level
clock/GPIO/SysTick code, and an Arm GCC build. No NXP SDK, CMSIS headers, RTOS,
C library startup, or semihosting is linked into the firmware.

**Classroom tutorial.** Open [From reset to RGB](docs/TUTORIAL.html) in a browser
for the illustrated lesson, downloadable lab sources, exercises and bench commands.

**Student textbook.** [Bare metal from zero](docs/TEXTBOOK.html) explains the
project from no prior knowledge. It covers microcontroller and Arm Cortex-M33
basics, installation, how the folder was designed, the compiler and linker,
every file line by line, flashing and debugging, and porting to other MCUs.

**Intended board behavior:** D13 cycles red → green → blue → off. Each state
lasts about the number of milliseconds set in `src/main.c`. The first hardware
session used 500 ms. The internal FRO12M/SIRC is selected explicitly.

**Compiler validation (19 November 2026).** The firmware built with Arm GCC
10.3.1 on Windows and 14.2.1 on Linux. All eight image-validator tests passed.

**Physical board validation.** pyOCD read back all 1,812 bytes of the Windows
build successfully. D13 cycled red → green → blue → off after SW1 reset and
again after a power cycle. [Hardware session record](docs/BRINGUP.md#cold-boot-acceptance-record)

## Build on Windows

Install Python 3 and [Arm GNU Toolchain](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads).
Choose the **arm-none-eabi** toolchain for the Cortex-M33. The
`aarch64-none-elf` toolchain from your earlier Cortex-A72/QEMU lab is for a
different architecture and cannot build this project.

Extract the project, open PowerShell in its folder, and run:

```powershell
arm-none-eabi-gcc --version
py -3 tools/build.py
py -3 -m unittest discover -s tests -v
```

If the compiler is not on PATH, point at its actual `bin` directory:

```powershell
py -3 tools/build.py --toolchain-bin "C:\ArmGNU\bin"
```

`C:\ArmGNU\bin` is an example; use your installation path. The builder also
accepts an `ARM_GNU_BIN` environment variable. It invokes tools directly, so
paths containing spaces do not need a shell workaround.

## Build on Linux or macOS

With `arm-none-eabi-gcc` and its binutils on PATH:

```sh
python3 tools/build.py
python3 -m unittest discover -s tests -v
```

`make` and `make test` are optional wrappers. To remove generated outputs:

```sh
python3 tools/build.py --clean
```

The builder performs these stages explicitly and prints every command:

1. Assemble `src/startup.S` and compile the C files for Cortex-M33/Thumb.
2. Link with `linker/mcxn236_flash.ld`, without default startup or libraries.
3. Produce ELF, Intel HEX, raw BIN, map, symbol, and disassembly files.
4. Validate all 172 vectors, the initial stack, boot metadata, and `.data`/`.bss` placement.

`libgcc` is permitted for compiler support routines; the current image has no
unresolved symbols. Soft-float ABI avoids needing to initialize the FPU.

## Files to read first

| File | What you will learn |
| --- | --- |
| `src/startup.S` | MSP/MSPLIM, VTOR, reset entry, `.data` copy, `.bss` clearing, default exceptions |
| `linker/mcxn236_flash.ld` | Flash/RAM placement, load versus run addresses, stack reservation |
| `include/mcxn236_regs.h` | Small, explicit memory-mapped register definitions |
| `src/system.c` | Boot handover cleanup and selecting the 12 MHz clock |
| `src/led.c` | Port clocks, reset release, pin mux, direction, atomic GPIO set/clear |
| `src/systick.c` | 1 ms interrupt and wrap-aware elapsed-time calculation |
| `src/main.c` | The RGB sequence; change `g_blink_period_ms` to change its speed |
| `tools/build.py` | Compiler, assembler, linker, objcopy, objdump, and image verification |
| `docs/BRINGUP.md` | Flashing, GDB inspection, and power-cycle validation |
| `docs/SOURCES.md` | Official references and the exact NXP source revision checked |

## Board and memory mapping

| Item | Assignment |
| --- | --- |
| MCU / CPU | MCXN236VDF / Cortex-M33 |
| Red LED | GPIO4 pin 18 / P4_18 |
| Green LED | GPIO4 pin 19 / P4_19 |
| Blue LED | GPIO4 pin 17 / P4_17 |
| LED polarity | Active low: output 0 = on, output 1 = off |
| GPIO4 base | `0x4009E000` |
| PORT4 base | `0x4011A000`; PCR registers start at offset `0x80` |
| GPIO pin mux | ALT0, encoded as 0 |
| Internal flash | `0x00000000`–`0x000FFFFF` (1 MiB) |
| Data SRAM used | `0x20000000`–`0x20037FFF` (224 KiB) |
| Initial stack pointer | `0x20038000`, with 4 KiB reserved below it |
| Additional SRAMX | 96 KiB at `0x04000000`, unused in this exercise |

The linker uses the same flash and SRAM regions as NXP's device linker file.
It reserves the first 1 KiB for vectors, with code starting at `0x400`. SRAM
ECC is disabled before the startup code makes any C call, matching NXP's
development memory layout. A future ECC-enabled exercise needs a different
memory and initialization plan.

## Reset to main

The ROM hands over to the application's reset vector. Our startup masks
interrupts, disables SRAM ECC, initializes MSP/MSPLIM and VTOR, copies `.data`
from flash into SRAM, clears `.bss`, and calls `system_init()` followed by
`main()`. `main()` configures the RGB pins and SysTick, then enables interrupts.
Every unused external IRQ has a weak default handler; define its named C
handler from `include/irq_handlers.def` when adding a driver.

The ROM-facing header is a **type-0 plain development image**. Its length is
filled by the linker at offset `0x20`; image type, CRC/extended-header field,
and load-address field are zero. This targets the usual unprovisioned board
configuration allowing plain images. It is not a signed or provisioned image.

The development startup also follows NXP's glitch-detector initialization.
It changes volatile registers only. No CMPA, CFPA, fuse, or debug-security
provisioning is performed. Production security initialization is outside this
first LED exercise.

## Continue in Codex

Open this extracted folder as the Codex/VS Code workspace. `AGENTS.md` records
the project goal and validation commands. In VS Code, the supplied build task
uses `python`; make that command available on PATH or use the terminal commands
above. The next milestone is switch input, followed by GPIO interrupt,
UART, timer/PWM, I2C, then SPI, one driver at a time.
