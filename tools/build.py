#!/usr/bin/env python3
"""Build with Arm GNU Toolchain on Windows, Linux, or macOS; no SDK required."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

from verify_image import verify_image

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
NAME = "frdm_mcxn236_rgb"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--toolchain-bin", type=Path,
                        default=os.environ.get("ARM_GNU_BIN"),
                        help="directory containing arm-none-eabi-gcc (or use PATH)")
    parser.add_argument("--clean", action="store_true", help="remove build outputs and exit")
    args = parser.parse_args()
    if args.clean:
        if BUILD.exists():
            shutil.rmtree(BUILD)
        return

    def tool(suffix):
        name = f"arm-none-eabi-{suffix}"
        if args.toolchain_bin:
            path = args.toolchain_bin.resolve() / (name + (".exe" if os.name == "nt" else ""))
            if path.is_file():
                return str(path)
        else:
            path = shutil.which(name)
            if path:
                return path
        raise FileNotFoundError(f"Cannot find {name}. Add Arm GNU Toolchain to PATH or use --toolchain-bin.")

    gcc, objcopy, objdump, size, nm = (tool(s) for s in ["gcc", "objcopy", "objdump", "size", "nm"])
    BUILD.mkdir(exist_ok=True)
    log = []

    def run(command, output=None):
        log.append(command)
        print("+", " ".join(str(part) for part in command), flush=True)
        if output:
            result = subprocess.run(command, cwd=ROOT, check=True, text=True,
                                    stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            output.write_text(result.stdout, encoding="utf-8")
            if result.stderr:
                print(result.stderr, file=sys.stderr)
            return result.stdout
        subprocess.run(command, cwd=ROOT, check=True)
        return None

    version = subprocess.check_output([gcc, "--version"], text=True).splitlines()[0]
    cpu = ["-mcpu=cortex-m33", "-mthumb", "-mfloat-abi=soft"]
    common = cpu + ["-g3", "-Og", "-Wa,--noexecstack", "-ffreestanding", "-fno-builtin", "-fno-common",
                    "-fno-stack-protector", "-ffunction-sections", "-fdata-sections",
                    "-fno-unwind-tables", "-fno-asynchronous-unwind-tables",
                    f"-ffile-prefix-map={ROOT}=.", "-Iinclude"]
    cflags = common + ["-std=c11", "-Wall", "-Wextra", "-Werror", "-Wconversion",
                       "-Wshadow", "-Wmissing-prototypes"]
    sources = ["src/startup.S", "src/system.c", "src/led.c", "src/systick.c", "src/main.c"]
    objects = []
    for source in sources:
        obj = "build/" + Path(source).stem + ".o"
        flags = common if source.endswith(".S") else cflags
        run([gcc, *flags, "-c", source, "-o", obj])
        objects.append(obj)
    elf = f"build/{NAME}.elf"
    binary = f"build/{NAME}.bin"
    run([gcc, *cpu, "-nostdlib", "-nostartfiles", "-Tlinker/mcxn236_flash.ld",
         "-Wl,--gc-sections,--build-id=none,--fatal-warnings",
         f"-Wl,-Map=build/{NAME}.map", *objects, "-lgcc", "-o", elf])
    run([objcopy, "-O", "binary", "--gap-fill", "0xFF", elf, binary])
    run([objcopy, "-O", "ihex", elf, f"build/{NAME}.hex"])
    run([objdump, "-d", "-S", elf], BUILD / f"{NAME}.lst")
    symbol_text = run([nm, "-n", elf], BUILD / f"{NAME}.symbols.txt")
    symbols = {}
    for line in symbol_text.splitlines():
        fields = line.split()
        if len(fields) == 3:
            try:
                symbols[fields[2]] = int(fields[0], 16)
            except ValueError:
                pass
    checks = verify_image((ROOT / binary).read_bytes(), symbols)
    size_text = run([size, elf], BUILD / f"{NAME}.size.txt")
    print(size_text, end="")
    report = {"compiler": version, "image": checks,
              "validation": "compile/link and image layout only; hardware not tested",
              "commands": log}
    (BUILD / "build_report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("Image checks passed:", checks)
    print("Outputs:", BUILD)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"Build failed: {error}", file=sys.stderr)
        sys.exit(1)
