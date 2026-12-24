# Building Bar Controls

> For current development, use the [SDK 2 source and host checks](../sdk2/README.md). The packaging and device instructions below refer to earlier releases. For the 1.46 build, start from the [matching source](https://github.com/erhenius/OP-XY-Bar-Controls/tree/ff17297b0d160c4c7563d7afafe0a50013d9ae3a).

The repository root is a TE Builder extension source. The manifest in `extension-bundle.json` pins the SDK revision and the checksum of the Bar Controls integration patch. SDK 1.46 supports extension-only builds.

## Prepare a standalone SDK

Run from the Bar Controls repository root with Git, Python 3.11 or later, and a C++17 host compiler. Use a fresh SDK checkout.

```sh
bar_dir="$PWD"
sdk_dir="$bar_dir/../open-xy-bar-sdk"
format_dir="$bar_dir/../xy-format"
git clone https://github.com/etcetc000/open-xy.git "$sdk_dir"
git -C "$sdk_dir" checkout --detach 2c4c7f426c7e9ca7e0c123f6551c1a3f0d4053ae
python3 tools/prepare_sdk.py "$sdk_dir"
git clone https://github.com/kmorrill/xy-format.git "$format_dir"
git -C "$format_dir" checkout --detach b153d03e87b2808ea9ce11584379030c2303a019
```

The XY format checkout is needed only for the host project tests.

## Verify the extension

```sh
python3 "$sdk_dir/sdk.py" test --extension "$bar_dir/extension/bar_controls"
python3 tests/check_playback.py "$sdk_dir" "$format_dir"
python3 tests/check_companion.py "$sdk_dir" "$format_dir"
```

`check_playback.py` also runs `check_release.py`. It sends BAR through the SDK control queue and numbered keys through the BAR panel. A stock test double optionally advances the page on release. The tests cover all 16 tracks, each valid bar in one- to eight-bar patterns, both release orders, stopped and playing transport, and an immediate follow-up tap.

The other checks cover gestures, bar indication, playback rows, edit capacity, BAR and LED inputs, and project save and reopen. The companion tests exercise the production codec with host substitutes for the stock device calls.

## On-device check for 0.1.1-rc.4

Use a disposable eight-bar pattern. With playback stopped, select bar 3 and release the number first. Repeat with BAR first. Try quick and slow releases. Do the same while playing, reading the edit strip rather than the playback badge. Check bar 8 for wraparound, and choose 2 then 6 during one BAR hold. The edit bar should stay on the last selection. A separate BAR tap should advance exactly once. Confirm Shift + BAR + a number still selects track scale.

## Build firmware

Use your own compatible OS 1.2.1 image and the SDK’s supported Blackfin toolchain. Set the image path below and choose a fresh output directory.

```sh
stock_os="/absolute/path/to/os.ldr"
python3 "$sdk_dir/sdk.py" toolchain fetch
python3 "$sdk_dir/sdk.py" build --extension "$bar_dir/extension/bar_controls" \
  --stock-os "$stock_os" --profiling off --out "$bar_dir/../bar-native-build"
```

Toolchain and installation details are in the [pinned SDK build guide](https://github.com/etcetc000/open-xy/blob/2c4c7f426c7e9ca7e0c123f6551c1a3f0d4053ae/docs/build.md).

## Package for GitHub

Run `python3 tools/package_manager.py` from the repository root to generate the TE Builder source ZIP and its checksum in `release/`. Run `python3 tools/package_manager.py --check` to compare the archive with the checkout. The GitHub workflow runs this check and the host tests. Device verification is separate from the host tests and module link.
