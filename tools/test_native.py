"""Run protocol fixtures and application timing, power, crash, and credential checks.

Needs Clang or GCC with a native linker (Visual Studio Build Tools on Windows).
"""
from pathlib import Path
import shutil
import subprocess
import sys
from generate_shared_credentials import generate

ROOT = Path(__file__).resolve().parents[1]
PC = ROOT / "components" / "pgpemu" / "src" / "pc"
SUITES = [
    "adv_state", "autobutton", "battery", "config_storage", "config_secrets", "crash_report",
    "forget_pairings", "handshake_multi", "known_devices", "led_pattern", "lifetime_stats",
    "pgp_control_protocol", "pgp_ota", "settings", "stats", "write_lengths",
]


def main():
    cc = shutil.which("clang") or shutil.which("gcc")
    cxx = shutil.which("clang++") or shutil.which("g++")
    if not cc or not cxx:
        raise SystemExit("Install Clang or GCC (and a native linker) to run firmware host tests.")
    build = ROOT / ".cache" / "native-tests"
    build.mkdir(parents=True, exist_ok=True)
    generate(ROOT / "config/shared-go-plus.json", build / "shared_go_plus.h")
    jobs = [(name, cc, PC / f"test_{name}.c", "-std=gnu17") for name in SUITES]
    jobs.append(("refresh", cxx, ROOT / "tests" / "test_refresh.cpp", "-std=c++17"))
    jobs.append(("crash_xtensa", cc, ROOT / "tests" / "test_crash_xtensa.c", "-std=gnu17"))
    jobs.append(("credentials", cc, ROOT / "tests" / "test_credentials.c", "-std=gnu17"))
    jobs.append(("diag_store", cc, ROOT / "tests" / "test_diag_store.c", "-std=gnu17"))
    jobs.append(("led_feedback", cxx, ROOT / "tests" / "test_led_feedback.cpp", "-std=c++17"))
    jobs.append(("audio_feedback", cxx, ROOT / "tests" / "test_audio_feedback.cpp", "-std=c++17"))
    jobs.append(("audio_power", cxx, ROOT / "tests" / "test_audio_power.cpp", "-std=c++17"))
    failures = []
    for name, compiler, source, standard in jobs:
        output = build / (name + (".exe" if sys.platform == "win32" else ""))
        command = [compiler, standard, "-I" + str(PC / "stubs"), "-I" + str(build), "-I" + str(ROOT / "components/pgpemu/src"), str(source), "-o", str(output)]
        result = subprocess.run(command, cwd=build, capture_output=True, text=True)
        if result.returncode:
            print(f"FAIL {name}: compilation\n{result.stdout}{result.stderr}")
            failures.append(name)
            continue
        result = subprocess.run([str(output)], cwd=ROOT, capture_output=True, text=True)
        if result.returncode:
            print(f"FAIL {name}: execution\n{result.stdout}{result.stderr}")
            failures.append(name)
        else:
            print(f"PASS {name}")
    print(f"{len(jobs) - len(failures)}/{len(jobs)} native suites passed")
    return int(bool(failures))


if __name__ == "__main__":
    raise SystemExit(main())
