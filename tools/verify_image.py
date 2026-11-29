#!/usr/bin/env python3
"""Check the ROM-facing plain image; this does not replace a board boot test."""
import argparse
from pathlib import Path
import struct

VECTOR_COUNT = 172
FLASH_LIMIT = 0x100000
RAM_START = 0x20000000
RAM_END = 0x20038000


def verify_image(data, symbols=None):
    """Raise ValueError for an invalid development-image layout."""
    if not 0x402 <= len(data) <= FLASH_LIMIT:
        raise ValueError("Image must contain the vector reservation and flash code")
    vectors = struct.unpack_from(f"<{VECTOR_COUNT}I", data)
    sp = vectors[0]
    if not RAM_START < sp <= RAM_END or sp % 8:
        raise ValueError("Initial MSP must be 8-byte aligned in the data SRAM")
    if vectors[8] != len(data):
        raise ValueError("Header length at 0x20 must match the complete flash image")
    if vectors[9] != 0 or vectors[10] != 0 or vectors[13] != 0:
        raise ValueError("Expected a type-0 plain flash image with no CRC/load address")
    handlers = list(range(1, 8)) + [11, 12, 14, 15] + list(range(16, VECTOR_COUNT))
    for slot in handlers:
        value = vectors[slot]
        if not value & 1:
            raise ValueError(f"Vector {slot} is missing its Thumb bit")
        if not 0x400 <= (value & ~1) < len(data):
            raise ValueError(f"Vector {slot} points outside flash code")
    if symbols is not None:
        required = ["__Vectors", "Reset_Handler", "SysTick_Handler", "__StackTop",
                    "__StackLimit", "__image_size", "__data_load", "__data_start",
                    "__data_end", "__bss_start", "__bss_end"]
        missing = set(required) - symbols.keys()
        if missing:
            raise ValueError(f"Missing linker symbols: {sorted(missing)}")
        if symbols["__Vectors"] != 0 or vectors[1] != (symbols["Reset_Handler"] | 1):
            raise ValueError("Flash vectors do not match the ELF reset symbols")
        if vectors[15] != (symbols["SysTick_Handler"] | 1):
            raise ValueError("SysTick vector does not match the linked handler")
        if sp != symbols["__StackTop"] or len(data) != symbols["__image_size"]:
            raise ValueError("Binary metadata differs from the linked ELF")
        start, end = symbols["__data_start"], symbols["__data_end"]
        bss_start, bss_end = symbols["__bss_start"], symbols["__bss_end"]
        if not RAM_START <= start <= end <= bss_start <= bss_end <= symbols["__StackLimit"]:
            raise ValueError("C runtime sections overlap or extend into the stack")
        if any(value % 4 for value in [start, end, bss_start, bss_end, symbols["__data_load"]]):
            raise ValueError("Startup copy/clear boundaries must be word aligned")
        if symbols["__data_load"] + end - start != len(data):
            raise ValueError("Initialized data is missing from the end of the binary")
    return {"bytes": len(data), "vectors": VECTOR_COUNT, "initial_sp": hex(sp),
            "reset_vector": hex(vectors[1]), "image_type": 0}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    args = parser.parse_args()
    try:
        result = verify_image(args.binary.read_bytes())
    except (OSError, ValueError) as error:
        parser.exit(1, f"Image check failed: {error}\n")
    print("Image checks passed:", result)


if __name__ == "__main__":
    main()
