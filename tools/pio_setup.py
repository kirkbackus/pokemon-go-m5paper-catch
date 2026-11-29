"""Fetch pinned board libraries before ESP-IDF configures its components."""
Import("env")  # type: ignore[name-defined] # provided by PlatformIO/SCons
import runpy
from pathlib import Path

runpy.run_path(str(Path(env["PROJECT_DIR"]) / "tools" / "bootstrap.py"), run_name="__main__")
