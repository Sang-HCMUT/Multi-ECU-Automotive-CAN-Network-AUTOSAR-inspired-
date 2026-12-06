#!/usr/bin/env python3
"""
STM32F103 USB-UART TTL Flasher & Serial Telemetry Monitor.
Supports EPS, ABS, and Airbag nodes via STM32CubeProgrammer CLI and pyserial.
"""

import argparse
import glob
import os
import shutil
import subprocess
import sys
import time
from pathlib import Path

import serial
import serial.tools.list_ports

ROOT_DIR = Path(__file__).resolve().parent
NODES = ("EPS", "ABS", "Airbag")

DEFAULT_CLI_PATHS = [
    r"C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeProgrammer\bin\STM32_Programmer_CLI.exe",
]
DEFAULT_OBJCOPY_PATHS = [
    r"C:\Program Files (x86)\GNU Arm Embedded Toolchain\10 2021.10\bin\arm-none-eabi-objcopy.exe",
]


def find_executable(name: str, fallback_paths: list[str], st_glob: str) -> str | None:
    found = shutil.which(name)
    if found:
        return found
    for path in fallback_paths:
        if Path(path).is_file():
            return path
    for match in glob.glob(st_glob, recursive=True):
        if Path(match).is_file():
            return match
    return None


def find_binary(node: str) -> Path | None:
    node_dir = ROOT_DIR / node
    elf_candidates = [
        node_dir / "build" / f"{node}.elf",
        node_dir / "build" / "Debug" / f"{node}.elf",
        node_dir / "build" / "Release" / f"{node}.elf",
    ]
    for elf in elf_candidates:
        if elf.is_file():
            bin_path = elf.with_suffix(".bin")
            if not bin_path.is_file() or elf.stat().st_mtime > bin_path.stat().st_mtime:
                objcopy = find_executable(
                    "arm-none-eabi-objcopy",
                    DEFAULT_OBJCOPY_PATHS,
                    r"C:\ST\**\arm-none-eabi-objcopy.exe",
                )
                if not objcopy:
                    print(f"[ERROR] Found {elf} but arm-none-eabi-objcopy was not found.", file=sys.stderr)
                    return None
                print(f"[INFO] Converting {elf} -> {bin_path}")
                subprocess.run([objcopy, "-O", "binary", str(elf), str(bin_path)], check=True)
            if bin_path.is_file():
                return bin_path

    bin_candidates = [
        node_dir / "build" / f"{node}.bin",
        node_dir / "build" / "Debug" / f"{node}.bin",
        node_dir / "build" / "Release" / f"{node}.bin",
    ]
    for b in bin_candidates:
        if b.is_file():
            return b
    return None


def select_com_port(requested_port: str | None) -> str:
    if requested_port:
        return requested_port

    ports = sorted(serial.tools.list_ports.comports(), key=lambda p: p.device)
    if not ports:
        print("[ERROR] No COM ports detected. Check USB-UART TTL connection.", file=sys.stderr)
        sys.exit(1)
    if len(ports) == 1:
        print(f"[INFO] Auto-selected COM port: {ports[0].device} ({ports[0].description})")
        return ports[0].device

    print("[INFO] Available COM ports:")
    for idx, p in enumerate(ports):
        print(f"  [{idx}] {p.device} - {p.description}")
    choice = input("Select COM port index [0]: ").strip() or "0"
    return ports[int(choice)].device


def flash_swd(cli_path: str, app_bin: Path, node: str) -> int:
    print(f"[INFO] Flashing {node} via ST-Link (SWD) to 0x08000000...")
    cmd = [cli_path, "-c", "port=SWD", "-w", str(app_bin), "0x08000000", "-v", "-rst"]
    result = subprocess.run(cmd)
    if result.returncode == 0:
        print(f"\n[OK] Flashed {node} via ST-Link (SWD) successfully.")
    else:
        print(f"\n[FAIL] ST-Link SWD flash failed (ExitCode={result.returncode}).", file=sys.stderr)
    return result.returncode


def flash_uart(cli_path: str, app_bin: Path, node: str, port: str, baud: int) -> int:
    print("\n=== USB-UART TTL WIRING & BOOT0 ===")
    print("  USB-UART TX  ---> STM32 PA10 (USART1_RX)")
    print("  USB-UART RX  ---> STM32 PA9  (USART1_TX)")
    print("  USB-UART GND ---> STM32 GND")
    print("  1) Set BOOT0 = 1, BOOT1 = 0")
    print("  2) Press RESET on the STM32 board")
    print("===================================")
    input(f"Press Enter when ready to flash {node} via {port} ({baud} bps)...")

    cmd = [
        cli_path,
        "-c", f"port={port}", f"br={baud}", "p=even",
        "-w", str(app_bin), "0x08000000",
        "-v", "-s",
    ]
    result = subprocess.run(cmd)
    if result.returncode == 0:
        print(f"\n[OK] Flashed {node} successfully to 0x08000000 via {port}.")
        print("Set BOOT0 = 0 and press RESET to run the application.")
    else:
        print(f"\n[FAIL] UART flash failed (ExitCode={result.returncode}).", file=sys.stderr)
    return result.returncode


def monitor_serial(port: str, baud: int) -> None:
    print(f"\n[MONITOR] Listening on {port} @ {baud} bps (Ctrl+C to exit)...")
    try:
        with serial.Serial(port, baudrate=baud, timeout=0.1) as ser:
            while True:
                line = ser.readline()
                if line:
                    text = line.decode("utf-8", errors="replace").rstrip("\r\n")
                    ts = time.strftime("%H:%M:%S")
                    print(f"[{ts}] {text}")
    except KeyboardInterrupt:
        print("\n[MONITOR] Stopped.")


def main() -> int:
    parser = argparse.ArgumentParser(description="STM32F103 Flasher (ST-Link SWD / USB-UART) & Serial Monitor")
    parser.add_argument("--node", choices=NODES, help="Target ECU node to flash (EPS, ABS, Airbag)")
    parser.add_argument("--method", choices=("auto", "swd", "uart"), default="uart", help="Flash interface: swd (ST-Link), uart (USB-UART TTL), or auto (try SWD then UART)")
    parser.add_argument("--port", help="Serial COM port for UART flashing or monitor (e.g. COM4)")
    parser.add_argument("--baud", type=int, default=38400, help="UART bootloader baudrate (default: 38400)")
    parser.add_argument("--monitor", action="store_true", help="Open 115200 bps serial monitor after flashing")
    parser.add_argument("--monitor-only", action="store_true", help="Only open 115200 bps serial monitor")
    parser.add_argument("--monitor-baud", type=int, default=115200, help="Serial monitor baudrate (default: 115200)")
    args = parser.parse_args()

    if not args.monitor_only and not args.node:
        parser.error("--node is required unless --monitor-only is specified")

    if args.monitor_only:
        port = select_com_port(args.port)
        monitor_serial(port, args.monitor_baud)
        return 0

    cli_path = find_executable(
        "STM32_Programmer_CLI",
        DEFAULT_CLI_PATHS,
        r"C:\ST\**\STM32_Programmer_CLI.exe",
    )
    if not cli_path:
        print("[ERROR] STM32_Programmer_CLI.exe not found.", file=sys.stderr)
        return 1

    app_bin = find_binary(args.node)
    if not app_bin:
        print(f"[ERROR] Binary for {args.node} not found. Build {args.node} first.", file=sys.stderr)
        return 1

    rc = 1
    if args.method in ("auto", "swd"):
        rc = flash_swd(cli_path, app_bin, args.node)
        if rc == 0:
            if args.monitor:
                port = select_com_port(args.port)
                monitor_serial(port, args.monitor_baud)
            return 0
        if args.method == "swd":
            return rc
        print("[INFO] Falling back to USB-UART TTL...")

    port = select_com_port(args.port)
    rc = flash_uart(cli_path, app_bin, args.node, port, args.baud)
    if rc == 0 and args.monitor:
        input("Set BOOT0 = 0, press Enter, then press RESET on STM32 to start logging...")
        monitor_serial(port, args.monitor_baud)
    return rc


if __name__ == "__main__":
    sys.exit(main())
