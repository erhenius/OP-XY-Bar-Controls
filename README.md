# Bar Controls for OP-XY

**0.2.0 · SDK 2** &nbsp; [Download the module and source](https://github.com/erhenius/OP-XY-Bar-Controls/raw/main/release/Bar-Controls-0.2.0.zip) · [Install or build](sdk2/README.md) · [Release notes](CHANGELOG.md)

Play an eight-bar phrase from a single pattern. Hold **BAR** and press a numbered accidental to jump straight to a bar. A small badge at the right edge follows the transport, so you can edit one bar and still see which bar is sounding.

![OCTET track 4 piano roll across eight bars, with the playing bar highlighted](docs/OCTET.gif)

*OCTET, track 4. This diagram uses the notes from the included project. The bright section marks the playing bar.*

## What changed in 0.2.0

**The edit bar stays where you put it.** Hold BAR, press a numbered accidental, then release either key first. A separate tap on BAR still advances once. The fix was confirmed on an OP-XY running Liminal Operator RC2.

**Check your base first.** The module requires the **BAR1 service** in Liminal Operator RC2 or a compatible build. Standard Open-XY 0.9.0 and Liminal Operator RC1 lack this service. The standalone [SDK patch and build instructions](sdk2/README.md) are included for developers. Morph is optional. This release contains no OS image.

## Install on a compatible base

1. Back up your projects and the existing `open-xy` folder. Save a copy of the previous module if present.
2. Place [bar_controls.xymod](release/bar_controls.xymod) in `open-xy/modules/`. In `open-xy/settings.json`, set `modules.bar_controls.enabled` to `true`. Keep all other entries and `state.json` intact.
3. Restart the OP-XY. Bar Controls loads at startup. It uses no AUX slot or instrument number. Try BAR + 2 on a track with at least two bars.

Already using the working RC2 module? You can keep it. The executable code is identical.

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

## Source and compatibility

Use [sdk2/](sdk2/) for current development. The root `extension/` and `extension-bundle.json` remain the earlier builder inputs. [SDK 1.46 source ZIP](https://github.com/erhenius/OP-XY-Bar-Controls/raw/main/release/Bar-Controls-0.1.1-rc.4.zip) · [Earlier builds](https://github.com/erhenius/OP-XY-Bar-Controls/raw/main/docs/BUILDING.md) · [Licenses](LICENSES/README.md)
