"""Build a format-4 Bar Controls package with an SDK 2 Blackfin toolchain."""
from pathlib import Path
import argparse
import sys

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("sdk", type=Path, help="Patched Open-XY checkout")
parser.add_argument("compiler", type=Path, nargs="?", help="Directory containing bin/bfin-elf-g++")
parser.add_argument("output", type=Path, nargs="?", help="New output directory outside both repositories")
parser.add_argument("--check-only", action="store_true", help="Verify the shipped package without compiling")
args = parser.parse_args()
here = Path(__file__).resolve().parent
sdk = args.sdk.resolve()
sys.path.insert(0, str(sdk))
from tooling import extensions
from tooling.loadable import container, verifier
from tooling.native import configuration, active_services, service_users, sdk_unit_defines
from tooling.native.loaded import package_machines

profile, machines, _ = configuration([], None, memory="full", loader_base=True)
if ("liminal_bars" not in active_services(profile, service_users(machines))
        or "-DOPXY_LIMINAL_BARS=1" not in sdk_unit_defines(profile, machines)):
    raise SystemExit("Missing BAR service. See sdk2/README.md.")
extension = extensions.extension_at(here / "extension/bar_controls")
if args.check_only:
    package = here.parent / "release/bar_controls.xymod"
else:
    if not args.compiler or not args.output:
        parser.error("Supply compiler and output for a build")
    compiler = args.compiler.resolve()
    out = args.output.resolve()
    package_machines(out, compiler / "bin", compiler, [extension],
                     catalog_entries={"bar_controls": {"tag": "0.2.0"}})
    package = out / "bar_controls.xymod"

data = package.read_bytes()
for address in (0x825e0000, 0x83620000, 0x89700000):
    verifier.verify_package(data, "bar_controls", address=address)
meta = container.unpack(data)["manifest"]
if (meta["version"], meta["id"], meta["kind"]) != ("0.2.0", "bar_controls", "extension"):
    raise SystemExit("Wrong version or package identity")
print("Verified Bar Controls 0.2.0 at three simulated addresses", package)
