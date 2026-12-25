"""Build the portable Windows x64 application with Zig's bundled MinGW."""
import argparse
import os
from pathlib import Path
import struct
import subprocess
import sys
import zipfile

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / "build" / "SeaWindow.exe"


def run(*args):
    subprocess.run(args, cwd=ROOT, check=True)


def verify_gui():
    data = EXE.read_bytes()
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    machine = struct.unpack_from("<H", data, pe + 4)[0]
    subsystem = struct.unpack_from("<H", data, pe + 24 + 68)[0]
    if data[pe:pe+4] != b"PE\0\0" or machine != 0x8664 or subsystem != 2:
        raise ValueError("Expected a Windows x64 GUI executable")
    if b"asInvoker" not in data or b"\x89PNG\r\n\x1a\n" not in data:
        raise ValueError("Missing manifest or icon resource")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--test", action="store_true", help="Build tests and run on Windows")
    parser.add_argument("--rc", help="Use a standalone rc-compatible resource compiler")
    options = parser.parse_args()
    run(sys.executable, "-B", "bake.py", "--share")
    rc = [options.rc] if options.rc else ["zig", "rc"]
    run(*rc, "/Iwindows", "/fobuild/SeaWindow.res", "windows/SeaWindow.rc")
    cc = ["zig", "cc", "-target", "x86_64-windows-gnu", "-std=c11", "-O2", "-s",
          "-Wall", "-Wextra", "-Wno-unused-parameter", "-Ibuild", "-Isea",
          "Engine.c", "windows/Raster.c"]
    run(*cc, "windows/App.c", "build/SeaWindow.res", "-Wl,--subsystem,windows",
        "-luser32", "-lgdi32", "-lshell32", "-ladvapi32", "-o", "build/SeaWindow.exe")
    verify_gui()
    if options.test:
        test = EXE.with_name("test-raster.exe")
        run(*cc, "windows/TestRaster.c", "-o", str(test))
        if os.name == "nt":
            run(str(test))
            run(str(EXE), "--self-test")
        else:
            print("Cross-compiled only: run test-raster.exe and SeaWindow.exe --self-test on Windows.")
    archive = EXE.with_name("SeaWindow-Windows-x64.zip")
    with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as bundle:
        bundle.write(EXE, EXE.name)
    print(archive)


if __name__ == "__main__":
    main()
