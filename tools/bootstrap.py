"""Fetch the exact M5Stack sources used to build this firmware (requires git)."""
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEPS = {
    "M5Unified": "96576a14247ddc935149145aa6b51943464120f1",
    "M5GFX": "28d47949bdc84f30881623476f555398e2194313",
}


def bootstrap():
    for name, revision in DEPS.items():
        target = ROOT / "components" / name
        stamp = target / ".paper-catch-revision"
        if stamp.is_file() and stamp.read_text().strip() == revision:
            continue
        # Never overwrite an existing, possibly locally modified checkout.
        if target.exists():
            raise SystemExit(f"{target} already exists without the expected revision stamp. "
                             "Move it aside before bootstrapping.")
        target.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run(["git", "init", str(target)], check=True, stdout=subprocess.DEVNULL)
        subprocess.run(["git", "-C", str(target), "remote", "add", "origin",
                        f"https://github.com/m5stack/{name}.git"], check=True)
        subprocess.run(["git", "-C", str(target), "fetch", "--depth", "1", "origin", revision], check=True)
        subprocess.run(["git", "-C", str(target), "checkout", "--detach", "FETCH_HEAD"], check=True)
        stamp.write_text(revision + "\n")


if __name__ == "__main__":
    bootstrap()
