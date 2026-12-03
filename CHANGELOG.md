# Changelog

## 0.1.1-rc.1

Review build for Open-XY staging at `5266e906` (SDK 1.35). Native verification on stock OS 1.2.1 is pending.

## 0.1.0

First public release. The extension source and both SDK integration patches are byte-identical to 0.1.0-dev.12, which passed the on-device acceptance check.

- Eight-bar navigation, track scale gestures, an expanded BAR strip and a transport-aware bar badge.
- Independent 240-note patterns on eight instrument tracks, with upper-bar notes visible in the stock BAR piano roll and step LEDs.
- Project companion save and reload, including the OS 1.2.1 save-copy path.
- OCTET demonstration project and host regression checks covering 1,920 notes.

The 32-bit host build reserved about 138 KiB of extension working storage before executable code. The display change accounts for about 28.5 KiB. A matched native A/B build is needed for the exact Blackfin footprint in a particular machine selection.
