# Bar Controls on SDK 2

**Local development only.** [bar_controls](bar_controls/extension.json) is a self-contained SDK 2 prototype. The SDK can select it on its own. Hardware still needs a provider for the editor and immediate key events. Use the [standalone release](../docs/BUILDING.md) for SDK 1.46.

## Test this extension separately

Copy just `sdk2/bar_controls` into your development workspace. In a clean [Open-XY checkout at 8779452](https://github.com/etcetc000/open-xy/blob/87794526be0cb18f8de28b8b303408a2c9d74066/docs/extensions.md#local-platform-extensions), with the copy in the parent folder, run the following command.

```sh
python3.12 -B sdk.py test --extension ../bar_controls --allow-local-platform-extensions --no-cpu
```

With a verified Blackfin toolchain, replace `test` with `compile` and replace `--no-cpu` with `--out ../bar_controls-dev` using a fresh output directory. This links a development module only. A successful link does not establish hardware support. The local prototype requires explicit opt-in and is excluded from the web builder and catalog.

[The GUI unit](bar_controls/platform/bar_navigation/Controller.cpp) owns the pending BAR gesture. The [SDK extension](bar_controls/extension.cpp) registers one queued callback. The immediate input provider passes the numbered key through `positionOf` and `immediate`. `connect` requires all four editor functions. If the editor is absent or has disconnected, stock retains the event. Disconnect on project replacement to drop pending gestures.

## BAR ownership

[Navigation.hpp](bar_controls/platform/bar_navigation/include/opxy/experimental/bar_navigation/Navigation.hpp) separates two input paths. The numbered key arrives immediately. The SDK delivers the queued BAR release after normal key processing. A timer would also suppress the musician’s next quick tap, so ownership ends with the gesture.

1. Pass a numbered key to `press`. Map the ten accidentals in order, from 1 through 9 and then 0, to positions 1 through 10. Use zero for unrelated keys. Hold BAR to select a page. Shift delegates scale selection to the normal handler.
2. The port cancels the stock tap and selects an available bar once. Confirm the editor actually reached that bar before remembering it. On a four-bar pattern, BAR + 6 instead remembers the current page and leaves the pattern length alone.
3. Pass the post-stock control to `queued`. A single extra page advance, including wrap, can be undone only on the accepted BAR release in the same project, generation, pattern, track and length. Either key may come up first. A different press cancels the pending repair.
4. The port must restore the **edit page only**. Never repeat a note-bank exchange or move the transport. Return an empty editor while loading. Call `disconnect` on loss of ownership.

## Device integration

[Open-XY #666](https://github.com/etcetc000/open-xy/issues/666) tracks the editor capability. The [extension API](https://github.com/etcetc000/open-xy/blob/87794526be0cb18f8de28b8b303408a2c9d74066/sdk/include/opxy/extension/Extension.hpp) exposes the queued event. The immediate numbered chord, tap cancellation, current edit page and guarded page selection still need a platform provider. The host [adapter](tests/QueueAdapter.hpp) models this contract. It supplies the editor while the generated SDK registry dispatches to the same controller unit used in the prototype.

The legacy eight-bar implementation also depends on the dense note banks, page limit and project serializer. The [SDK policy](https://github.com/etcetc000/open-xy/blob/87794526be0cb18f8de28b8b303408a2c9d74066/sdk/protected.json) protects the project serializer. The [local loader](https://github.com/etcetc000/open-xy/blob/87794526be0cb18f8de28b8b303408a2c9d74066/tooling/local_platform.py) accepts four-byte call and jump declarations. The earlier implementation uses two- and eight-byte changes as well. This package leaves the profile and protected SDK files intact. It cannot safely offer eight-bar editing or saving on the instrument yet.

## Reproduce the full repository checks

Use a C++17 compiler, Git and Python 3.12. Run these commands from the extension repository root with an unused sibling directory named `open-xy`.

```sh
git clone --no-checkout https://github.com/etcetc000/open-xy.git ../open-xy
git -C ../open-xy checkout --detach 87794526be0cb18f8de28b8b303408a2c9d74066
python3.12 -IB tools/check_sdk2.py ../open-xy --sanitize
```

The check uses temporary build files. It needs no stock OS, project, other extension or connected instrument. The SDK pin matches [Open-XY staging at 8779452](https://github.com/etcetc000/open-xy/blob/87794526be0cb18f8de28b8b303408a2c9d74066/docs/extensions.md). The optional sanitizer flag enables AddressSanitizer and UndefinedBehaviorSanitizer on the C++ fixtures built by the checker.

### Host coverage

The checker verifies the legacy integration checksum, extracts three source files in a temporary directory, runs the four extension tests, then compares the earlier handler and SDK 2 navigation through the generated subscriber and SDK control queue. Each handles 4,608 valid gestures across 16 tracks, 1–8 bars, both release orders, stopped and playing states, with and without a simulated extra advance. The SDK 2 run adds 10,752 unavailable selections, testing every starting page and the next tap. The tests also check wrap, scale, rapid reselection and stale context.

The extra advance is injected to reproduce the symptom. These tests cannot establish the cause or timing of a skip on the instrument. A device check should include BAR + 6 with eight and four bars, both release orders, a plain tap immediately afterwards and Shift + BAR scale selection.
