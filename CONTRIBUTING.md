# Contributing

Use the pinned SDK and run the checks in [Building from source](docs/BUILDING.md). For a visual or playback issue, include the OS, SDK and extension version, selected track and bar, and whether the transport was running or the edit bar was pinned. For save or reload issues, a disposable matching .xy and .oxy pair helps reproduce the problem.

If a change edits an SDK patch, update its SHA-256 digest in extension-bundle.json. Regenerate and verify the release ZIP when preparing a tagged release.
