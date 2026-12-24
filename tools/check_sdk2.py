"""Run Bar Controls against the SDK 2 extension tests and its actual control queue."""
from pathlib import Path
import argparse
import hashlib
import json
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SDK = "87794526be0cb18f8de28b8b303408a2c9d74066"


def run(*args, cwd):
    subprocess.run(args, cwd=cwd, check=True, timeout=180)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sdk", type=Path)
    parser.add_argument("--cxx", default="c++")
    parser.add_argument("--sanitize", action="store_true")
    args = parser.parse_args()
    sdk = args.sdk.resolve(strict=True)
    if subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=sdk, text=True).strip() != SDK:
        raise SystemExit("Expected Open-XY " + SDK)
    sys.path[:0] = [str(sdk), str(sdk/"tests")]
    from tooling import local_platform, platform_files
    from tooling.extensions import extension_at, generate_collection, generate_extension
    from test_extension_runtime import map_stock
    spec = json.loads((ROOT / "extension-bundle.json").read_bytes())
    patch_info, = spec["patches"]
    patch = ROOT / patch_info["path"]
    if hashlib.sha256(patch.read_bytes()).hexdigest() != patch_info["sha256"]:
        raise SystemExit("Companion source checksum mismatch")
    local = ROOT/"sdk2/bar_controls"
    run(sys.executable, "-B", "sdk.py", "test", "--extension", local,
        "--allow-local-platform-extensions", "--no-cpu", "--host-cxx", args.cxx, cwd=sdk)
    with tempfile.TemporaryDirectory(prefix="bar-sdk2-") as tmp:
        work = Path(tmp)
        # Read only the three source units used by the legacy test. No native
        # build profile, SDK tooling or instruction changes are applied.
        platform = Path("sdk/platform/opxy-1.2.1")
        paths = ["sdk/include/opxy/bar_controls_input.hpp",
                 "sdk/include/opxy/bar_controls_view.hpp", str(platform/"bar_controls.cpp")]
        run("git", "apply", *("--include=" + p for p in paths), patch, cwd=work)
        target = work/"bar_controls"
        shutil.copytree(ROOT/spec["extension"], target)
        shutil.copytree(work/"sdk/include/opxy", target/"opxy")
        run(sys.executable, "-B", "sdk.py", "test", "--extension", target,
            "--no-cpu", "--host-cxx", args.cxx, cwd=sdk)

        # The official SDK fixture substitutes memory and device calls. Use the
        # actual generated subscriber, runtime and stock queue on the host.
        map_stock(work)
        ext = extension_at(target)
        generate_extension(work, ext)
        generate_collection(work, [ext], input_features=False)
        (work/"ExtensionStock.cpp").write_text((sdk/platform/"extension/ExtensionStock.cpp").read_text())
        adapter = (work/platform/"bar_controls.cpp").read_text()
        adapter = adapter.replace('"stock.hpp"', '"Stock.hpp"').replace('"note_container.hpp"', '"NoteContainer.hpp"')
        (work/"bar_controls.cpp").write_text(adapter)
        case = (ROOT/"tests/bar_release.cpp").read_text()
        case = case.replace("<extension_runtime.cpp>", "<ExtensionRuntime.cpp>")
        case = case.replace("<extension_stock.cpp>", "<ExtensionStock.cpp>")
        test = work/"release.cpp"
        split = "int main() {"
        if case.count(split) != 1 or not case.rstrip().endswith("}"):
            raise SystemExit("Check the queue test entry point")
        test.write_text(case)
        flags = ["-O2", "-Wall", "-Wextra", "-Werror", "-DOPXY_PLAIN_EXTENSIONS"]
        if args.sanitize:
            flags += ["-fsanitize=address,undefined", "-fno-omit-frame-pointer", "-fno-sanitize-recover=all"]
            if sys.platform.startswith("linux"):
                flags.append("-no-pie")
        includes = (work, target, ROOT / "sdk2", ROOT / "sdk2/tests", sdk/"sdk/include", sdk/"sdk/platform", *platform_files.INCLUDES)
        binary = work/"test-release"
        def check(name, *units):
            print(name, flush=True)
            run(args.cxx, "-std=c++17", *flags, *("-I"+str(p) for p in includes), test, *units, "-o", binary, cwd=sdk)
            run(binary, cwd=work)

        check("Existing BAR release handler through the SDK 2 queue")
        # Replace just the adapter for a second run through the same fixture.
        # Its direct key input and editor services are supplied by test doubles.
        (work/"bar_controls.cpp").write_text(
            "opxy::u32 sdk_bar_press(void*, const opxy::u32*);\n"
            "opxy::u32 sdk_bar_shift_press(void*, const opxy::u32*);\n")
        case = case.replace("if (failures[0] || failures[1])", "if (cases != 4608 || failures[0] || failures[1])")
        case = case.replace(split, '#include "QueueAdapter.hpp"\n' + split +
                            '\n    assert(bar_controls::v2::connect({readEditor, cancelTap, selectPage, restorePage}));')
        test.write_text(case.rstrip()[:-1] + '\n#include "Unavailable.inc"\n}\n')
        with local_platform.session([{"extension": str(local)}], True) as stage:
            ext = extension_at(local)
            generate_extension(work, ext)
            generate_collection(work, [ext], input_features=False)
            includes = (work, local, ROOT/"sdk2/tests", *local_platform.headers(local),
                        sdk/"sdk/include", sdk/"sdk/platform", *platform_files.INCLUDES)
            check("SDK 2 local service through the generated queue",
                  *(path for path, _ in stage.units.values()))


if __name__ == "__main__":
    main()
