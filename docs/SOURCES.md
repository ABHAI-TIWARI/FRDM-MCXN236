# Sources and implementation decisions

Verified on 19 November 2026. No downloaded SDK files are required to build.

NXP reference repository commit: `8a289764d763ad06e0c3a05c885644ed98b970af`.

| Official source | Used for |
| --- | --- |
| [MCXN236.h](https://github.com/nxp-mcuxpresso/mcux-sdk/blob/8a289764d763ad06e0c3a05c885644ed98b970af/devices/MCXN236/MCXN236.h) | Register addresses, offsets, bit definitions; 172 vectors |
| [board.h](https://github.com/nxp-mcuxpresso/mcux-sdk/blob/8a289764d763ad06e0c3a05c885644ed98b970af/boards/frdmmcxn236/board.h) | RGB pins and active-low behavior |
| [startup_MCXN236.S](https://github.com/nxp-mcuxpresso/mcux-sdk/blob/8a289764d763ad06e0c3a05c885644ed98b970af/devices/MCXN236/gcc/startup_MCXN236.S) | Core/external vector order, MSP/MSPLIM/VTOR setup |
| [MCXN236_flash.ld](https://github.com/nxp-mcuxpresso/mcux-sdk/blob/8a289764d763ad06e0c3a05c885644ed98b970af/devices/MCXN236/gcc/MCXN236_flash.ld) | 1 MiB flash, 224 KiB data SRAM, separate 96 KiB SRAMX |
| [system_MCXN236.c](https://github.com/nxp-mcuxpresso/mcux-sdk/blob/8a289764d763ad06e0c3a05c885644ed98b970af/devices/MCXN236/system_MCXN236.c) | SRAM ECC and development glitch-detector initialization |
| [fsl_clock.c](https://github.com/nxp-mcuxpresso/mcux-sdk/blob/8a289764d763ad06e0c3a05c885644ed98b970af/devices/MCXN236/drivers/fsl_clock.c) | SCG source switching and divider encoding |
| [fsl_clock.h](https://github.com/nxp-mcuxpresso/mcux-sdk/blob/8a289764d763ad06e0c3a05c885644ed98b970af/devices/MCXN236/drivers/fsl_clock.h) | FRO12M source and SCG clock-gate mapping |
| [NXP LED pin configuration](https://github.com/nxp-mcuxpresso/mcuxsdk-examples/blob/7f27ca7c319e51594e04afa50139515d780f6575/_boards/frdmmcxn236/driver_examples/gpio/led_output/pin_mux.c) | ALT0 GPIO mux, input buffer enabled, low drive strength |
| [NXP device-family pack descriptor](https://mcuxpresso.nxp.com/cmsis_pack/repo/NXP.MCXN236_DFP.pdsc) | Independently confirms flash/SRAM ranges and the MCXN236VDF variant |
| [NXP board page](https://www.nxp.com/design/design-center/development-boards-and-designs/FRDM-MCXN236) | Board identity, MCU-Link CMSIS-DAP debug interface |
| [NXP getting-started guide](https://www.nxp.com/document/guide/getting-started-with-frdm-mcxn236:GS-FRDM-MCXN236) | Board connection and first-application workflow |
| [MCX N23x security reference manual](https://www.nxp.com/docs/en/reference-manual/MCXN23xSRM.pdf), section 9.5 | Plain-image header; type 0 bypasses CRC checking in development configurations |
| [pyOCD target support](https://pyocd.io/docs/target_support.html) | Device-family packs, exact target discovery, generic-target limitations |
| [pyOCD installation](https://pyocd.io/docs/installing) | Host debug tooling installation |

## Choices for this exercise

- The selected clock is 12 MHz, rather than the maximum 150 MHz. The code leaves the ROM voltage and flash-wait-state configuration in place when switching down to this clock. PLL and power optimization are separate later exercises.
- The ordinary peripheral aliases (0x400... / 0x401...) follow NXP's default non-TrustZone build. This is a single-image development exercise, not a secure/non-secure application pair.
- The header uses the core vector-table reserved words for NXP image metadata. All real core exception entries, including SecureFault, remain handlers. The image length includes initialized data stored in flash.
- The ROM can reject an otherwise valid plain image if board boot/security settings require a different image type. This project does not modify those settings.
- The initial stack is exactly the top of NXP's contiguous 224 KiB data SRAM; Cortex-M stacks descend before storing. SRAMX is not contiguous with that region and is not added to its length.
- The default handler records IPSR without using the C stack, then stops. It does not attempt fault recovery.
- The Arm GNU compiler and binutils used for validation came from Debian trixie packages, GCC 14.2.1 and binutils 2.44. Compiler binaries are not redistributed in the project archive.

## Reference fingerprints

These SHA-256 values identify the vendor reference bytes inspected during setup.

| File | SHA-256 |
| --- | --- |
| `MCXN236.h` | `0f07a954b1017ade43e97b338267ff5767e2d2027cbcf193de5f0d530442a809` |
| `board.h` | `fdeab82af478c2afb4a573b8588d62d3fe6ef7383ea730b4a02251143644546b` |
| `startup_MCXN236.S` | `d13d6c7ab729fe81d1aeaf400b7160db5a84aa434ee629b78cd7f2f7853dec78` |
| `MCXN236_flash.ld` | `a2b74bad069da541ba158e02cc62393ac364dad6722b6d1e317a715059a38549` |
| `system_MCXN236.c` | `0759c4ef3d1f0062a94ea6b4ca78ffc8540f7c6406750fc4e6ee1c60177d28ae` |
| `fsl_clock.c` | `989d8dc2fc7ff437dd3032ede9614e33d971e26c363212a8cba8a13d65db43bc` |
| `fsl_clock.h` | `794e8240a935ba189317bda4a9314325d614a1d880de457ee82fa8de85d76d12` |
