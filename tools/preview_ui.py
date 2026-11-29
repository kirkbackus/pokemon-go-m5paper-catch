"""Test the real C++ screen renderer and export native-size PNG previews.

Needs a C++17 compiler (Visual Studio Build Tools on Windows) and Pillow.
No device, credentials, or browser are used.
"""
from pathlib import Path
import os
import shutil
import subprocess
import sys

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]


def compile_ui(build):
    source = ROOT / "tests/test_paper_ui.cpp"
    exe = build / ("paper_ui.exe" if sys.platform == "win32" else "paper_ui")
    if sys.platform == "win32":
        vswhere = Path(os.environ.get("ProgramFiles(x86)", "C:/Program Files (x86)")) / (
            "Microsoft Visual Studio/Installer/vswhere.exe")
        if not vswhere.is_file():
            raise SystemExit("Install Visual Studio C++ Build Tools to render the UI on Windows.")
        install = subprocess.check_output([
            str(vswhere), "-latest", "-products", "*", "-requires",
            "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"
        ], text=True).strip()
        setup = Path(install) / "VC/Auxiliary/Build/vcvars64.bat"
        args = ["cl", "/nologo", "/std:c++17", "/EHsc", "/utf-8", "/W4", "/WX", str(source),
                "/Fo" + str(build / "paper_ui.obj"), "/Fe" + str(exe)]
        script = build / "build_ui.cmd"
        script.write_text(f'@echo off\ncall "{setup}" >nul\nif errorlevel 1 exit /b 1\n'
                          + subprocess.list2cmdline(args) + '\n')
        subprocess.run(["cmd.exe", "/c", str(script)], cwd=ROOT, check=True)
    else:
        compiler = os.environ.get("CXX") or shutil.which("clang++") or shutil.which("g++")
        if not compiler:
            raise SystemExit("Install Clang or GCC to render the UI.")
        subprocess.run([compiler, "-std=c++17", "-Wall", "-Wextra", "-Werror", str(source),
                        "-o", str(exe)], cwd=ROOT, check=True)
    return exe


def gallery(output, names, filename, columns):
    rows = (len(names) + columns - 1) // columns
    sheet = Image.new("RGB", (columns * 416, rows * 632), "#dddddd")
    draw = ImageDraw.Draw(sheet)
    for i, name in enumerate(names):
        x, y = (i % columns) * 416, (i // columns) * 632
        draw.text((x + 8, y + 5), name, fill="black")
        with Image.open(output / (name + ".png")) as image:
            sheet.paste(image, (x + 8, y + 24))
    sheet.save(output / filename)


def main():
    build = ROOT / ".cache/native-tests"
    output = ROOT / ".cache/firmware-ui"
    build.mkdir(parents=True, exist_ok=True)
    output.mkdir(parents=True, exist_ok=True)
    exe = compile_ui(build)
    subprocess.run([str(exe), str(output)], cwd=ROOT, check=True)
    names = []
    for path in sorted(output.glob("*.ppm")):
        with Image.open(path) as image:
            image.save(path.with_suffix(".png"))
        names.append(path.stem)
    core = ['connected', 'lifetime', 'mixed', 'large', 'empty', 'all-caught']
    gallery(output, core, 'gallery-core.png', 3)
    gallery(output, [n for n in names if n not in core], 'gallery-states.png', 4)
    print(f"UI checks passed: {len(names)} screen previews and 330 boundary combinations.")
    print(f"Previews: {output}")


if __name__ == '__main__':
    main()
