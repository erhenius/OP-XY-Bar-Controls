# Building Bar Controls

The repository root is a TE Builder extension source. The two integration patches and their hashes are listed in `extension-bundle.json`. The first patch supports extension-only builds. The second supplies the Bar Controls services for the pinned OS and SDK.

## Prepare a standalone SDK

Run from the Bar Controls repository root with Git, Python 3.11 or later, and a C++11 host compiler. Use a fresh SDK checkout.

```sh
bar_dir="$PWD"
sdk_dir="$bar_dir/../open-xy-bar-sdk"
format_dir="$bar_dir/../xy-format"
git clone https://github.com/etcetc000/open-xy.git "$sdk_dir"
git -C "$sdk_dir" checkout --detach 5266e9065c01e52441dd2f0ac248068a47638a6a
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

These checks cover gestures, bar indication, playback rows, edit capacity, BAR and LED inputs, and project save and reopen. The companion tests exercise the production codec with host substitutes for the stock device calls.

## Build firmware

Use your own compatible OS 1.2.1 image and the SDK’s supported Blackfin toolchain. Set the image path below and choose a fresh output directory.

```sh
stock_os="/absolute/path/to/os.ldr"
python3 "$sdk_dir/sdk.py" toolchain fetch
python3 "$sdk_dir/sdk.py" build --extension "$bar_dir/extension/bar_controls" \
  --stock-os "$stock_os" --profiling off --out "$bar_dir/../bar-native-build"
```

Toolchain and installation details are in the [pinned SDK build guide](https://github.com/etcetc000/open-xy/blob/5266e9065c01e52441dd2f0ac248068a47638a6a/docs/build.md).

## Package for GitHub

Run `python3 tools/package_manager.py` from the repository root to generate the TE Builder source ZIP and its checksum in `release/`. Run `python3 tools/package_manager.py --check` to compare the archive with the checkout. The GitHub workflow runs this check and the host tests. The new archive is a review candidate pending native verification.
