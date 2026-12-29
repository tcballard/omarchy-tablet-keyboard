# Omarchy Keyboard

The service owns a single child process. The optional bar button calls the drawerkeyboard IPC target. Opening the app starts a local window. Only Share can start listening. The standalone launcher can run without Quickshell.

- On aarch64 the native Qt Quick controller translates contacts into key edges, relative motion and scroll events. The UI follows the paired host's theme.
- On x86-64 the receiver checks the Hyprland session and exposes one encrypted session bound to a private IPv4 address. The Wayland client owns the virtual keyboard and pointer.
- Session credentials are ephemeral. No existing Omarchy plugin database or pairing is read or changed.

See [session design](docs/SESSION.md) for the trust model, disconnect policy and protocol. See [validation](docs/VALIDATION.md) for what has been tested.

## Experimental backends

The optional Blood and optimised C++ builds use the same Qt adapter interface in native/backend.h. The tablet comparison keeps the stock receiver fixed. See [hardware comparison](docs/IPAD-BENCH.md) for build variants, measurement limits and isolation from the installed plugin.
