# Changelog

## 0.2.0

Bar Controls now keeps the selected edit bar when you release BAR and the numbered key in either order. The fix includes wraparound from bar 8 to 1. A separate BAR tap still advances once.

**Requires a BAR1-capable base** such as Liminal Operator RC2. Standard Open-XY 0.9.0 and RC1 lack BAR1. The module loads at startup and uses no machine number or AUX slot. Morph is optional.

- On a compatible base, copy `bar_controls.xymod` to `open-xy/modules/`, enable `modules.bar_controls.enabled` in your existing `open-xy/settings.json` and restart. Keep your other entries and state file.
- The ZIP includes the module, source, SDK integration, tests and instructions. It contains no firmware. Back up each project with its matching .oxy and any player companions.
- The skip fix was confirmed on XY2 running RC2. The stable module has identical executable sections. Existing RC2 users can keep their module.
- The separate, standalone base patch passed host tests. It has not been tested on a device independently of RC2.

## 0.1.1-rc.4

- Keep the selected edit bar when BAR and a numbered key are released in either order. The SDK's queued control callback checks for a one-bar advance, including wraparound, after stock handles BAR release. A separate BAR tap still pages immediately.
- Only restore a confirmed selection on the same project generation, track, pattern and bar count. The correction leaves the note banks alone.
- Add a host regression through the SDK key queue. It simulates an unwanted stock advance. The trigger on a physical OP-XY still needs confirmation.

## 0.1.1-rc.3

Ported the standalone integration to Open-XY SDK 1.43 at `1059d7ae`. The SDK now supports extension-only collections directly. Native firmware and hardware verification are pending for this candidate.

## 0.1.1-rc.2

Prepared the same Bar Controls behavior for Open-XY SDK 1.38 at `487db4cc`, with the extension-only collection change from open-xy PR #644. The host checks cover eight-bar editing and the cold reopen of 240 notes on each of eight instrument tracks. Native verification of this SDK revision is pending.

## 0.1.1-rc.1

Review build for Open-XY staging at `5266e906` (SDK 1.35). Native verification on stock OS 1.2.1 is pending.

## 0.1.0

First public release. The extension source and both SDK integration patches are byte-identical to 0.1.0-dev.12, which passed the on-device acceptance check.

- Eight-bar navigation, track scale gestures, an expanded BAR strip and a transport-aware bar badge.
- Independent 240-note patterns on eight instrument tracks, with upper-bar notes visible in the stock BAR piano roll and step LEDs.
- Project companion save and reload, including the OS 1.2.1 save-copy path.
- OCTET demonstration project and host regression checks covering 1,920 notes.

The 32-bit host build reserved about 138 KiB of extension working storage before executable code. The display change accounts for about 28.5 KiB. A matched native A/B build is needed for the exact Blackfin footprint in a particular machine selection.
