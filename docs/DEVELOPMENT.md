# Development

Run `./tests/run` on a clean checkout with Node 22 or later. This checks the template, metadata, checksums, keymap structure and packaging. Run `make -B` on the desktop or `make -B controller` on the tablet to rebuild. A rebuild changes the tracked binary checksums. Check changes before updating them. The native test procedure is in [validation](VALIDATION.md).

The app can run directly using [the launcher](../bin/open). Use `./install` for user-local installation. Only runtime files and the local CPU build are installed. On Omarchy run `omarchy plugin validate .`, record `omarchy-version`, test both bar orientations, reopening, reload, shutdown, lock handling and theme changes. Record live evidence in ACCEPTANCE.json only after running those checks. Workbench commands require local trust.

Follow [the release checklist](RELEASE.md) separately. No marketplace listing or verified host version is claimed.
