"""Build the pinned ESP32 firmware on macOS/Linux without accessing a device."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys
import tarfile
import urllib.request

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
CLI_VERSION = "1.6.0"
CORE_VERSION = "4.0.0"
LIBRARIES = (
    "Adafruit BusIO@1.17.4", "Adafruit GFX Library@2.0.0", "Adafruit SSD1306@2.5.17",
    "JPEGDEC@1.8.5", "bb_spi_lcd@2.9.10", "JPEGENC@1.1.0", "Arducam_Mega@3.0.0",
    "ArduinoJson@7.4.3",
)
FQBN = "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB,CDCOnBoot=default"
CLI = BUILD / "tools/arduino-cli"
CONFIG = BUILD / "arduino-cli.yaml"


def fetch(url):
    return urllib.request.urlopen(
        urllib.request.Request(url, headers={"User-Agent": "iotcam-build"}), timeout=60)


def install_cli():
    system = {"Darwin": "macOS", "Linux": "Linux"}.get(platform.system())
    arch = {"arm64": "ARM64", "aarch64": "ARM64", "x86_64": "64bit", "AMD64": "64bit"}.get(platform.machine())
    if not system or not arch:
        raise RuntimeError("Supported hosts: macOS/Linux arm64 or x86_64. On Windows use build-firmware.ps1.")
    name = f"arduino-cli_{CLI_VERSION}_{system}_{arch}.tar.gz"
    with fetch(f"https://api.github.com/repos/arduino/arduino-cli/releases/tags/v{CLI_VERSION}") as response:
        release = json.load(response)
    asset = next((a for a in release["assets"] if a["name"] == name), None)
    if not asset or not (asset.get("digest") or "").startswith("sha256:"):
        raise RuntimeError("Official Arduino CLI release has no matching download/digest")
    archive = CLI.parent / name
    download = archive.with_suffix(".part")
    digest = hashlib.sha256()
    print(f"Downloading {name} and verifying its official SHA-256", flush=True)
    try:
        with fetch(asset["browser_download_url"]) as response, download.open("wb") as output:
            while chunk := response.read(1024 * 1024):
                digest.update(chunk)
                output.write(chunk)
        if digest.hexdigest() != asset["digest"][7:]:
            raise RuntimeError("Arduino CLI download checksum mismatch")
        download.replace(archive)
    finally:
        download.unlink(missing_ok=True)
    # Extract only the executable; never unpack arbitrary archive paths/symlinks.
    temporary = CLI.with_suffix(".tmp")
    try:
        with tarfile.open(archive) as bundle:
            member = bundle.getmember("arduino-cli")
            if not member.isfile():
                raise RuntimeError("Unexpected executable in Arduino CLI archive")
            with bundle.extractfile(member) as source, temporary.open("wb") as output:
                shutil.copyfileobj(source, output)
        temporary.chmod(0o755)
        temporary.replace(CLI)
    finally:
        temporary.unlink(missing_ok=True)


def run_cli(*args):
    subprocess.run([str(CLI), *args, "--config-file", str(CONFIG)], cwd=ROOT, check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--install", action="store_true", help="Install the pinned tools/libraries under ignored build/")
    parser.add_argument("--jobs", type=int, default=min(4, os.cpu_count() or 1))
    parser.add_argument("--sketch", choices=("iotcam", "spi_probe"), default="iotcam")
    parser.add_argument("--console", choices=("uart", "native-usb"), default="uart",
                        help="Application Serial transport; UART/CH343 remains the default")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    if platform.system() not in ("Darwin", "Linux"):
        parser.error("On Windows use scripts/build-firmware.ps1")
    CLI.parent.mkdir(parents=True, exist_ok=True)
    if args.install and not CLI.exists():
        install_cli()
    if not CLI.exists():
        parser.error("Run scripts/build-firmware.py --install first")
    version = json.loads(subprocess.check_output([str(CLI), "version", "--format", "json"], text=True))
    if version.get("VersionString") != CLI_VERSION:
        raise RuntimeError(f"Expected Arduino CLI {CLI_VERSION} in {CLI}")
    # JSON is also valid YAML and safely quotes paths containing spaces.
    CONFIG.write_text(json.dumps({
        "board_manager": {"additional_urls": ["https://espressif.github.io/arduino-esp32/package_esp32_index.json"]},
        "directories": {"data": str(BUILD / "arduino-data"), "downloads": str(BUILD / "arduino-downloads"),
                        "user": str(BUILD / "arduino-user")},
    }, indent=2) + "\n", encoding="utf-8")
    if args.install:
        run_cli("core", "update-index")
        run_cli("core", "install", f"esp32:esp32@{CORE_VERSION}")
        run_cli("lib", "install", *LIBRARIES)
    wrapper = BUILD / "arduino-user/libraries/Arducam_Mega/src/Arducam/ArducamSpi.cpp"
    if not wrapper.exists():
        parser.error("Pinned libraries missing; run with --install")
    source = wrapper.read_text(encoding="utf-8")
    if "return SPI.begin();" in source:
        wrapper.write_text(source.replace("return SPI.begin();", "SPI.begin();"), encoding="utf-8")
    elif "SPI.begin();" not in source:
        raise RuntimeError("Unexpected Arducam SPI wrapper version")
    # The Windows cmd /c call prelink workaround must not be applied on macOS/Linux.
    output = BUILD / ("firmware" if args.sketch == "iotcam" else "spi-probe")
    fqbn = FQBN
    if args.console == "native-usb":
        fqbn = FQBN.replace("CDCOnBoot=default", "USBMode=hwcdc,CDCOnBoot=cdc")
        output = output.with_name(output.name + "-nativeusb")
    run_cli("compile", "--jobs", str(args.jobs), "--fqbn", fqbn,
            "--build-path", str(output), str(ROOT / "firmware" / args.sketch))
    binary = output / f"{args.sketch}.ino.bin"
    digest = hashlib.sha256(binary.read_bytes()).hexdigest()
    binary.with_suffix(".bin.sha256").write_text(f"{digest}  {binary.name}\n", encoding="ascii")
    print(f"Build complete: {binary}\nSHA-256: {digest}\nNo device opened or flashed.")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, RuntimeError, subprocess.CalledProcessError) as exc:
        print(f"Build failed: {exc}", file=sys.stderr)
        sys.exit(1)
