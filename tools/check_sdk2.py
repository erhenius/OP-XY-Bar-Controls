"""Check portable extension logic on the pinned SDK 2 host without altering either checkout."""
from pathlib import Path
import hashlib
import json
import subprocess
import sys
import tarfile
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SDK = "387f61321ff725949a370529003f1bffd57339d8"
HEADERS = ("bar_controls_input.hpp", "bar_controls_view.hpp")


def run(*args, cwd):
    subprocess.run(args, cwd=cwd, check=True)


def main():
    if len(sys.argv) != 2:
        raise SystemExit("Pass the path to the Open-XY SDK 2 checkout")
    sdk = Path(sys.argv[1]).resolve(strict=True)
    spec = json.loads((ROOT / "extension-bundle.json").read_bytes())
    # Only the portable test interfaces are reused. The old platform patch
    # and its firmware services do not belong in this SDK checkout.
    patch_info, = spec["patches"]
    patch = ROOT / patch_info["path"]
    if hashlib.sha256(patch.read_bytes()).hexdigest() != patch_info["sha256"]:
        raise SystemExit("Companion source checksum mismatch")
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        archive = work / "sdk.tar"
        run("git", "archive", "-o", archive, SDK, cwd=sdk)
        with tarfile.open(archive) as source:
            source.extractall(work, filter="data")
        run("git", "apply", *("--include=sdk/include/opxy/" + h for h in HEADERS),
            patch, cwd=work)
        run(sys.executable, "-B", "sdk.py", "test", "--extension", ROOT / spec["extension"],
            "--no-cpu", "--host-cxx", "g++", "--cxx", "clang++", cwd=work)


if __name__ == "__main__":
    main()
