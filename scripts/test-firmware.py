"""Run offline Python, native C++, and JPEG export checks on macOS/Linux."""
import os
from pathlib import Path
import shlex
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
LIBS = BUILD / "arduino-user/libraries"


def run(*command):
    subprocess.run(command, cwd=ROOT, check=True)


def main():
    if os.name == "nt":
        raise RuntimeError("On Windows use scripts/test-firmware.ps1")
    for library in ("ArduinoJson", "JPEGDEC", "JPEGENC"):
        if not (LIBS / library / "src").is_dir():
            raise RuntimeError("Install the pinned libraries with scripts/build-firmware.py --install first")
    compiler = shlex.split(os.environ.get("CXX", "c++"))
    run(sys.executable, "-m", "unittest", "discover", "-s", "tests", "-v")
    filters = BUILD / "test_filters"
    run(*compiler, "-std=c++17", "-O2", "tests/test_filters.cpp", "-o", str(filters))
    run(str(filters))
    camera = BUILD / "test_camera_config"
    run(*compiler, "-std=c++17", "-O2", "tests/test_camera_config.cpp", "-o", str(camera))
    run(str(camera))
    publication = BUILD / "test_publication"
    exports = BUILD / "test_firmware"
    run(*compiler, "-std=c++17", "-O2", "-I", str(LIBS / "ArduinoJson/src"),
        "tests/test_publication.cpp", "-o", str(publication))
    run(str(publication))
    retention = BUILD / "test_retention"
    run(*compiler, "-std=c++17", "-O2", "-I", str(LIBS / "ArduinoJson/src"),
        "tests/test_retention.cpp", "-o", str(retention))
    run(str(retention))
    # The codecs use __LINUX__ for their desktop (non-Arduino) implementation.
    # macOS uses its system runtime; MinGW's -static does not apply here.
    run(*compiler, "-std=c++17", "-O2", "-D__LINUX__",
        "-I", str(LIBS / "JPEGDEC/src"), "-I", str(LIBS / "JPEGENC/src"),
        "tests/test_firmware.cpp", str(LIBS / "JPEGDEC/src/JPEGDEC.cpp"),
        str(LIBS / "JPEGENC/src/JPEGENC.cpp"), "-o", str(exports))
    run(sys.executable, "tests/check_exports.py", "--binary", str(exports))
    print("All offline checks passed. No serial device or publishing service was contacted.")


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError, subprocess.CalledProcessError) as exc:
        print(f"Checks failed: {exc}", file=sys.stderr)
        sys.exit(1)
