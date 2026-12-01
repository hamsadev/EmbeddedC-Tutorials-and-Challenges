#!/usr/bin/env python3
"""Unified build, test, AVR cross-compile, and README output-sync script."""

from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILD_DIR = ROOT / "build"
AVR_BUILD_DIR = ROOT / "build-avr"
MODULES_DIR = ROOT / "modules"

AVR_FLAGS = [
    "-mmcu=atmega328p",
    "-DF_CPU=16000000UL",
    "-Os",
    "-std=c11",
    "-Wall",
    "-Wextra",
    "-Werror",
    "-Wconversion",
    "-pedantic",
]

OUTPUT_PATTERN = re.compile(
    r"(<!--\s*OUTPUT_START:([A-Za-z0-9_.-]+)\s*-->)(.*?)(<!--\s*OUTPUT_END:\2\s*-->)",
    re.DOTALL,
)

# simavr writes ANSI colour escapes around UART lines and prefixes its own
# diagnostics (ELF loader, UART config, timer trace, graceful-quit notice).
ANSI_ESCAPE = re.compile(r"\x1b\[[0-9;]*[A-Za-z]")
SIMAVR_NOISE_PREFIXES = (
    "Loaded ",
    "simavr:",
    "UART:",
    "TIMER:",
    "Starting ",
    "AVR_MMCU",
    "IRQ",
    "^C",
)


def clean_simavr_output(text: str) -> str:
    """Extract the firmware's own UART lines from raw simavr output.

    simavr >= 1.6 sends the simulated UART to stderr (its logger routes
    LOG_OUTPUT and below to stderr) and renders the CR/LF control bytes of
    each line as trailing '.' characters, so captured text must be normalised
    before it can be compared with the curated README blocks.
    """
    text = ANSI_ESCAPE.sub("", text)
    lines: list[str] = []
    for raw in text.replace("\r\n", "\n").split("\n"):
        line = raw.rstrip()
        if not line or line.startswith(SIMAVR_NOISE_PREFIXES):
            continue
        # Drop the '.' characters simavr substitutes for the line terminator.
        line = line.rstrip(".")
        if line:
            lines.append(line)
    return "\n".join(lines)


def run_cmd(
    cmd: list[str],
    cwd: Path | None = None,
    capture: bool = False,
    timeout: int | None = None,
) -> subprocess.CompletedProcess[str]:
    print(f"+ {' '.join(cmd)}")
    return subprocess.run(
        cmd,
        cwd=str(cwd or ROOT),
        text=True,
        encoding="utf-8",
        capture_output=capture,
        timeout=timeout,
        check=True,
    )


def detect_cmake_generator() -> list[str]:
    if os.name == "nt":
        if shutil.which("ninja"):
            return ["-G", "Ninja", "-DCMAKE_C_COMPILER=gcc"]
        if shutil.which("mingw32-make"):
            return ["-G", "MinGW Makefiles", "-DCMAKE_C_COMPILER=gcc"]
    return []


def configure_and_build_host() -> None:
    BUILD_DIR.mkdir(parents=True, exist_ok=True)
    cmake_args = ["cmake", "-S", str(ROOT), "-B", str(BUILD_DIR)] + detect_cmake_generator()
    run_cmd(cmake_args)
    run_cmd(["cmake", "--build", str(BUILD_DIR)])


def run_host_tests() -> None:
    run_cmd(["ctest", "--test-dir", str(BUILD_DIR), "--output-on-failure"])


def find_executable(target_name: str) -> Path | None:
    suffix = ".exe" if os.name == "nt" else ""
    candidates = list(BUILD_DIR.rglob(f"{target_name}{suffix}"))
    for c in candidates:
        if c.is_file():
            return c
    return None


def build_avr_targets(run_sim: bool = False) -> dict[str, str]:
    if not shutil.which("avr-gcc"):
        print("avr-gcc not found on PATH; skipping AVR build.")
        return {}

    AVR_BUILD_DIR.mkdir(parents=True, exist_ok=True)
    outputs: dict[str, str] = {}

    for manifest in sorted(MODULES_DIR.glob("*/avr/avr_targets.json")):
        data = json.loads(manifest.read_text(encoding="utf-8"))
        base_dir = manifest.parent
        for target in data.get("targets", []):
            name = target["name"]
            sources = [str((base_dir / src).resolve()) for src in target["sources"]]
            includes = [f"-I{(base_dir / inc).resolve()}" for inc in target.get("includes", [])]
            elf_path = AVR_BUILD_DIR / f"{name}.elf"
            hex_path = AVR_BUILD_DIR / f"{name}.hex"
            cmd = ["avr-gcc", *AVR_FLAGS, *includes, *sources, "-o", str(elf_path)]
            run_cmd(cmd)
            if shutil.which("avr-objcopy"):
                run_cmd(["avr-objcopy", "-O", "ihex", "-R", ".eeprom", str(elf_path), str(hex_path)])
            if shutil.which("avr-size"):
                size_help = subprocess.run(["avr-size", "--help"], text=True, capture_output=True)
                if "--mcu=" in size_help.stdout:
                    run_cmd(["avr-size", "--mcu=atmega328p", "--format=avr", str(elf_path)])
                else:
                    run_cmd(["avr-size", str(elf_path)])

            if run_sim and target.get("simavr", False):
                if not shutil.which("simavr"):
                    raise RuntimeError("simavr requested but not found on PATH")
                try:
                    proc = run_cmd(
                        ["simavr", "-m", "atmega328p", "-f", "16000000", str(elf_path)],
                        capture=True,
                        timeout=20,
                    )
                except subprocess.TimeoutExpired as exc:
                    raise RuntimeError(
                        f"simavr simulation for '{name}' did not terminate within the timeout"
                    ) from exc
                # simavr emits the firmware UART on stderr (v1.6) or stdout
                # (newer); merge both and strip simavr's own noise/colouring so
                # the result matches the curated README output blocks.
                captured = clean_simavr_output(proc.stdout + proc.stderr)
                expected = target.get("expect")
                if expected and expected not in captured:
                    raise RuntimeError(
                        f"simavr output for '{name}' missing expected '{expected}'. Got:\n{captured}"
                    )
                outputs[name] = captured

    return outputs


def format_output_block(text: str) -> str:
    clean = text.replace("\r\n", "\n").rstrip("\n")
    return f"\n<div dir=\"ltr\">\n\n```text\n{clean}\n```\n\n</div>\n"


def sync_readme_outputs(check_only: bool, avr_outputs: dict[str, str]) -> None:
    mismatches: list[str] = []

    for readme in sorted(MODULES_DIR.glob("*/README.md")):
        content = readme.read_text(encoding="utf-8")

        def replacer(match: re.Match[str]) -> str:
            start_tag, target_name, old_body, end_tag = match.groups()
            if target_name in avr_outputs:
                captured = avr_outputs[target_name]
            elif target_name.startswith("avr_"):
                # Keep existing AVR synced block when simavr isn't run locally
                return match.group(0)
            else:
                exe = find_executable(target_name)
                if exe is None:
                    raise RuntimeError(f"Target executable '{target_name}' referenced in {readme} was not built.")
                proc = run_cmd([str(exe)], capture=True)
                captured = proc.stdout

            new_body = format_output_block(captured)
            if new_body != old_body:
                mismatches.append(f"{readme.relative_to(ROOT)}:{target_name}")
            return f"{start_tag}{new_body}{end_tag}"

        updated = OUTPUT_PATTERN.sub(replacer, content)
        if not check_only and updated != content:
            readme.write_text(updated, encoding="utf-8")
            print(f"Updated outputs in {readme.relative_to(ROOT)}")

    if check_only and mismatches:
        print("ERROR: Out-of-sync README output blocks found:")
        for item in mismatches:
            print(f"  - {item}")
        sys.exit(1)


def main() -> None:
    parser = argparse.ArgumentParser(description="Build, test, and sync Embedded C tutorial outputs.")
    parser.add_argument("--skip-host", action="store_true", help="Skip host CMake build and CTest")
    parser.add_argument("--avr", action="store_true", help="Build AVR targets with avr-gcc")
    parser.add_argument("--simavr", action="store_true", help="Run AVR targets in simavr (implies --avr)")
    parser.add_argument("--sync", action="store_true", help="Write captured outputs into module READMEs")
    parser.add_argument("--check-sync", action="store_true", help="Fail if module READMEs are out of sync")
    args = parser.parse_args()

    if not args.skip_host:
        configure_and_build_host()
        run_host_tests()

    avr_outputs: dict[str, str] = {}
    if args.avr or args.simavr:
        avr_outputs = build_avr_targets(run_sim=args.simavr)

    if args.sync or args.check_sync:
        sync_readme_outputs(check_only=args.check_sync, avr_outputs=avr_outputs)


if __name__ == "__main__":
    main()
