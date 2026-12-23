# Bar Controls for OP-XY

## SDK 2 development on main

[Open-XY SDK 2 · 387f6132](https://github.com/etcetc000/open-xy/commit/387f61321ff725949a370529003f1bffd57339d8) · [SDK 1.46 source](https://github.com/erhenius/OP-XY-Bar-Controls/tree/ff17297b0d160c4c7563d7afafe0a50013d9ae3a)

The four host tests cover button handling, length, display and the playback badge. Edit-bar selection still needs a device service. See [Open-XY #666](https://github.com/etcetc000/open-xy/issues/666). The check uses only the companion headers in a temporary SDK copy. The existing standalone firmware package stays on SDK 1.46.

With the pinned SDK in a sibling folder named `open-xy`, run this check from the repository root.

```sh
python3.12 -IB tools/check_sdk2.py ../open-xy
```

Play an eight-bar phrase from a single pattern. Hold **BAR** and press a numbered accidental to jump straight to a bar. A small badge at the right edge follows the transport, so you can edit one bar and still see which bar is sounding.

![OCTET track 4 piano roll across eight bars, with the playing bar highlighted](docs/OCTET.gif)

*OCTET, track 4. This diagram uses the notes from the included project. The bright section marks the playing bar.*

**Earlier SDK 1.42 collection.** The Open-XY 0.0.8 collection for OP-XY OS 1.2.1 includes the `bar_controls` extension. A fresh build reproduced the baseline firmware digest. For a standalone build, use this repository’s documented SDK requirements. [Collection build and verification](https://github.com/erhenius/OP-XY-Mic-Trigger/blob/c6eddfa88a5ca1095d13f3c20a773ff55aa68e36/docs/BUILDING.md#sdk-142-collection-build)

## Legacy SDK 1.46 source

**[Download the SDK 1.46 source ZIP](https://github.com/erhenius/OP-XY-Bar-Controls/raw/ff17297b0d160c4c7563d7afafe0a50013d9ae3a/release/Bar-Controls-0.1.1-rc.4.zip)** · [Open-XY v0.0.8.5](https://github.com/etcetc000/open-xy/tree/v0.0.8.5) · OP-XY OS 1.2.1

**0.1.1-rc.4** addresses an intermittent extra page advance on BAR release. Both release orders passed host tests with a simulated extra advance. Device confirmation is pending. This package contains source code. Supply your own stock OS for the build.

The standalone tests cover all eight tracks, playback and editing. A separate process reopened the project with all 1,920 notes intact. Follow the [build guide](docs/BUILDING.md) to generate the candidate ZIP from this branch.

## Earlier SDK 1.17 release

Use **Bar Controls 0.1.0** with **OP-XY OS 1.2.1** and **Open-XY SDK API 1.17**. Import the [Bar Controls source ZIP](release/Bar-Controls-0.1.0.zip). Select the extension, build and stage the firmware for your XY, then install through your usual device workflow. For building directly with Open-XY, see [Building from source](docs/BUILDING.md).

## Play and edit

| Gesture | Result |
| --- | --- |
| Tap BAR | Use the stock BAR action. |
| BAR + plus or minus | Extend or shorten the current track, up to eight bars. |
| Hold BAR + accidental 1–8 | Pin an existing bar for editing. |
| Hold Shift + BAR + accidental 1–9 or 0 | Choose a stock track scale. |
| Shift + BAR + plus | Extend by copying a bar. In bars 5–8 the source is the corresponding bar from the first four. |
| BAR + step | Set the partial length of the final bar. |

Release BAR and the numbered key in either order. If you choose several bars during one hold, the last valid selection wins. You can tap BAR again immediately to advance once.

The BAR strip indicates the selected edit bar. The right-edge badge shows the playing bar during playback and the edit bar while stopped. The communications menu stays clear.

### Dense instrument patterns

Each of the eight instrument tracks can hold **240 notes across eight bars**, for **1,920 notes together**. This capacity applies to pattern 1 on a track with exactly one eight-bar pattern. The AUX tracks retain their stock note capacity. The BAR piano roll and step LEDs can show notes from either half while playback runs.

When the stock grid fills at 120 notes, **stop and pin the bar you want to edit**. Bar Controls brings that bar’s notes into the grid. You can then restart playback and enter another note if the track has room. A single bar can hold up to 120 notes in the editable grid. Held notes must be released before switching note banks. Undo across bank exchanges, trim, and pattern paste or replacement on dense takes remain unqualified.

### Save and transfer

The XY writes two files under the same name. The **.xy** stores the ordinary project and resident notes. The **.oxy** stores the additional notes alongside other extension data. **Keep the pair together** when copying or backing up a project. A companion matches one particular save by size and checksum. Saving over a dense project with firmware that lacks Bar Controls can discard its extra notes.

## Try OCTET

Copy [OCTET.xy](fixtures/OCTET.xy) and [OCTET.oxy](fixtures/OCTET.oxy) together into your XY’s projects folder. Press Play. The 114 BPM loop uses eight stock instrument presets and starts with 1,918 notes. Tracks 4 and 5 each have one slot left. The [OCTET guide](docs/OCTET.md) walks through filling both and reopening the result.

## Release and source

The first public release promotes the hardware-tested dev.12 implementation. Read the [release notes](CHANGELOG.md), [build instructions](docs/BUILDING.md), and [component licenses](LICENSES/README.md).
