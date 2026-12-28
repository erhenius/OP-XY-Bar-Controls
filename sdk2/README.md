# Bar Controls 0.2.0 · SDK 2

## Choose the right installation

| Current base | What to do |
| --- | --- |
| Liminal Operator RC2 with working Bar Controls | Keep using it. The stable module only changes package metadata and checksums. |
| A compatible full-memory loader with the BAR1 service | Install the module as described below. |
| Unmodified Open-XY 0.9.0, Liminal Operator RC1 or an unknown base | Check the base source first. A loader that accepts the file can still lack the BAR callbacks. |
| SDK 1.46 | Use the [legacy guide](https://github.com/erhenius/OP-XY-Bar-Controls/blob/main/docs/BUILDING.md) from the repository. This module targets SDK 2. |

Back up the existing module, settings and projects. Copy `release/bar_controls.xymod` to `open-xy/modules/bar_controls.xymod`. In the **existing** `modules` object of `open-xy/settings.json`, merge the following member, preserving other entries.

```json
"bar_controls": { "enabled": true }
```

Leave `state.json` alone. Restart to load the extension. To disable it, set the flag to `false` and restart. Disabling the module removes its panel controls. The base keeps the extra-note storage service. Save dense sessions with a compatible base and keep each .xy with its .oxy and any player sidecars.

## Why two parts are needed

The [module](extension/bar_controls/) selects BAR actions and the badge value. The [base service](integration/bar-service.patch) owns panel input, page selection, the eight-bar limit, display and companion storage. The module registers a queued-control callback at startup. The base sends it BAR1 events. The base can run without Morph.

A valid selection cancels the stock tap. The service forwards BAR release once and checks for a one-page advance, including wrap, in the same project generation, track, pattern and length. If the selection still matches, the first display frame can catch a delayed advance within 50 ms. Another press, a context change or expiry clears the guard. There is no polling loop. The playing bar is independent of the edit bar.

## Build and verify from source

Use a fresh checkout and Python 3.12. These commands start at the Bar Controls repository root or the extracted release root. Host checks use Linux with g++ and Git. The SDK and project codec are pinned. The standalone patch targets Open-XY 0.9.0 for OP-XY OS 1.2.1. It selects BAR only for builds with both `--loader-base` and `--memory full`. Do not apply it to a base that already contains BAR1.

```sh
git clone https://github.com/etcetc000/open-xy.git ../open-xy
git -C ../open-xy checkout --detach 293468ff23c3c1cee5dd6f9897b5b909e7fa4ef2
git -C ../open-xy apply --whitespace=error --index "$PWD/sdk2/integration/bar-service.patch"
git clone https://github.com/kmorrill/xy-format.git ../xy-format
git -C ../xy-format checkout --detach b153d03e87b2808ea9ce11584379030c2303a019
python3.12 -IB sdk2/build.py ../open-xy --check-only
python3.12 -IB tests/rc2/check.py ../open-xy ../xy-format
```

To build a new module, set up the [pinned Blackfin compiler](https://github.com/etcetc000/open-xy/blob/293468ff23c3c1cee5dd6f9897b5b909e7fa4ef2/docs/toolchain.md) under `../open-xy/local/toolchain`. Use a new output directory.

```sh
python3.12 -IB sdk2/build.py ../open-xy ../open-xy/local/toolchain ../bar-output
```

For the standalone base follow the [SDK build guide](https://github.com/etcetc000/open-xy/blob/293468ff23c3c1cee5dd6f9897b5b909e7fa4ef2/docs/build.md) with your own stock OS. The following example builds a fresh loader base only. Set `OPXY_STOCK_OS` to the absolute path of your own stock 1.2.1 image. Keep the image outside both checkouts. Preserve your collection layout if upgrading an existing system.

```sh
(cd ../open-xy && python3.12 -B sdk.py build --loader-base --memory full --profiling off \
  --stock-os "$OPXY_STOCK_OS" --stock-content profiles/opxy-1.2.1/content \
  --toolchain local/toolchain/bin --compiler local/toolchain --out ../bar-base)
```

## Validation scope

The RC2 build was tested on XY2. The separate standalone service patch was checked on the host. It still needs an independent firmware build and device test. The regression suite checks both key orders, a simulated late advance, separate taps, cancellation, wraparound, active playback and reopening 1,920 notes. The module verifier checks placement at three addresses. This release does not install firmware or replace project settings.
