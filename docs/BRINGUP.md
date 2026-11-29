# First hardware session

The first hardware session on 19 November 2026 verified the Windows-built image
on a FRDM-MCXN236 using the onboard MCU-Link. The operator observed the D13
sequence after a reset and a power cycle.

## Connect and discover

Connect a data-capable USB cable to **J10, the MCU-Link USB connector**. J11 is
the target USB connector. Leave the ISP button SW3 released for ordinary boot.
The project controls the RGB LED D13, not the power or reset indicator LEDs.

Install [pyOCD](https://pyocd.io/docs/installing) into a Python environment. On
Windows, one way to keep it isolated is:

```powershell
py -3 -m venv .venv
.\.venv\Scripts\python.exe -m pip install pyocd
.\.venv\Scripts\pyocd.exe list
.\.venv\Scripts\pyocd.exe pack install MCXN236VDF
.\.venv\Scripts\pyocd.exe list --targets
```

Use the MCXN236VDF target name printed by `list --targets`. The commands below
use `mcxn236vdf`, the name corresponding to that NXP pack variant. If the
installed pack lists a different name, substitute its exact name. The
`cortex_m` generic target does not include the required flash algorithm.

The remaining examples assume `pyocd` is on PATH (or the environment is
activated). If several probes are attached, select the correct unique ID with
the pyOCD `--uid` option.

## Program and observe

Programming replaces the application in internal flash. Save an existing
application first if you need it later. These instructions do not request a
chip-wide erase or change security provisioning.

```powershell
pyocd load --target mcxn236vdf --erase sector -O auto_unlock=false --base-address 0x0 build/frdm_mcxn236_rgb.bin
pyocd commander --target mcxn236vdf --connect attach -O auto_unlock=false -c 'compare 0x0 build/frdm_mcxn236_rgb.bin'
```

Press reset SW1. Expected application behavior is red, green, blue, then off.
The 500 ms reference build took about two seconds per cycle. For a new build,
multiply the `g_blink_period_ms` initializer in `src/main.c` by four. The
internal oscillator's tolerance and interrupt wakeup timing affect precision.

The BIN starts at internal flash address `0x00000000`. The compare command
reads the image back and checks every byte against the build output.

## Debug with GDB

Start a server in one terminal:

```powershell
pyocd gdbserver --target mcxn236vdf --port 3333
```

In another terminal, from the project root:

```powershell
arm-none-eabi-gdb build/frdm_mcxn236_rgb.elf
```

Then enter these GDB commands after the image has been programmed:

```gdb
target remote localhost:3333
monitor reset halt
thbreak main
continue
```

At the entry to `main`, before continuing:

```gdb
p/x g_startup_status
p g_blink_period_ms
p g_milliseconds
p g_completed_cycles
p/x g_fault_exception
x/16wx 0x00000000
x/wx 0xE000ED08
```

Expected: startup status `0x600D0001`, period matching the flashed initializer
(`500` in the reference build), counters `0`, fault `0`,
VTOR `0`. The vector table should begin with `0x20038000`, followed by an odd
Thumb reset address. After continuing, the millisecond counter should advance.
At a halt, change the period with `set variable g_blink_period_ms = 200`.

A reset-catching failure can be specific to a probe, firmware, or ROM
handover. Inspect the server log and current PC/VTOR before altering startup.
Avoid forcing PC to `main`: that bypasses the startup code this exercise is
intended to validate.

## Inspect peripheral state

After `led_init()` has executed:

| Register | Address | Expected relevant value |
| --- | --- | --- |
| SYSCON AHBCLKCTRL0 | `0x40000200` | Bits 17 and 23 set |
| PORT4 PCR17 / PCR18 / PCR19 | `0x4011A0C4` / `0x4011A0C8` / `0x4011A0CC` | MUX = 0, IBE = 1 |
| GPIO4 PDDR | `0x4009E054` | Bits 17–19 set |
| GPIO4 PDOR | `0x4009E040` | An illuminated LED's bit is 0 |
| SCG CSR | `0x40044010` | SCS field = 2, SIRC selected |
| SYSCON AHBCLKDIV | `0x40000380` | DIV field = 0, divide by 1 |
| SysTick LOAD | `0xE000E014` | 11999 |
| SysTick CTRL | `0xE000E010` | Low three bits = 7 |

Read GPIO's PDOR to inspect output state; PSOR/PCOR are write-only command
registers. Reading SysTick CTRL also clears its COUNTFLAG; the firmware does
not depend on that flag.

## Diagnose a stop

| Observation | Next check |
| --- | --- |
| No MCU-Link probe | J10, data cable, debugger firmware and USB drivers |
| No matching target | Install/check the NXP device pack, then repeat target listing |
| PC in ROM instead of this application | ISP button, actual flash contents, header, and existing boot configuration |
| `g_startup_status = 0xE001` | FRO12M/SIRC validity and SCG register access |
| `g_startup_status = 0xE002` | Clock-source switch did not complete |
| `g_startup_status = 0xE003` | AHB divider did not report stability |
| `g_fault_exception = 3` | HardFault: inspect CFSR `0xE000ED28`, HFSR `0xE000ED2C`, MMFAR `0xE000ED34`, BFAR `0xE000ED38` |
| `g_fault_exception >= 16` | Unexpected external IRQ number = value minus 16 |
| First color on, no further changes | SysTick LOAD/CTRL, PRIMASK, vector slot 15, `g_milliseconds` |
| Counters advance but no LED | Pin mux, PORT/GPIO clocks, direction, active-low wiring, attachments on shared pins |

## Cold-boot acceptance record

Do not equate reaching `main` under a debugger with successful power-cycle
boot. Disconnect the debug session, remove every source of board power,
reapply power with SW3 released, and observe the RGB pattern without debugger
intervention. Then test SW1 reset separately.

| Check | Current result |
| --- | --- |
| Strict Arm GCC compile/link | Passed on Windows with GCC 10.3.1 and previously on Linux with GCC 14.2.1 |
| Binary header/vector/runtime-section checks | Passed |
| Image-validator tests | 8 passed |
| Probe discovery, programming and readback | MCU-Link CMSIS-DAP V3.172, pyOCD 0.46.1, NXP MCXN236_DFP 26.09.00. All 1,812 bytes matched at address zero. |
| Inspection at entry to `main` | Pending |
| Live firmware counters | Startup status `0x600D0001`, fault exception 0, blink period 500 ms. The millisecond counter advanced and completed cycles increased from 25 to 27. |
| D13 sequence | Operator confirmed red → green → blue → off. Timing was assessed visually. |
| SW1 reset | Operator confirmed the pattern restarted. |
| Cold boot | Operator confirmed the pattern restarted after power was restored. |

The PCB revision was not recorded. The verified binary's SHA-256 was
`eef8c6fcbc3a1834cc9abb168f1bdf3335eb64d6b9cbe423060ff09af9443c18`.
