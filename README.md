<h1 align="center">Omarchy Keyboard</h1>

<p align="center">Pair a touch keyboard and trackpad with your desktop over the local network.</p>

<p align="center"><a href="https://github.com/tcballard/omarchy-badges"><img alt="Built for Omarchy: Plugin" height="20" src="https://raw.githubusercontent.com/tcballard/omarchy-badges/75975e5b5bf75e7ede3764bcd2950046f7abfe2c/badges/v1/omarchy-plugin.svg"></a></p>

**v0.0.1 · Hardware testing pending.** An emulated ARM64 controller typed into a headless x86-64 Wayland session over loopback. The physical iPad mini 4, Wi-Fi, XPS and live Omarchy plugin remain unverified.

[Compare the Blood and optimised C++ controllers on an iPad](docs/IPAD-BENCH.md). Both ARM64 builds are included under ab/ for side-by-side testing.

![Tokyo Night keyboard with integrated trackpad captured from the ARM64 controller under QEMU](docs/captures/Keyboard-Hybrid.png)

Built for Tom Ballard’s Drawer Project with [Orchard Linux](https://github.com/OrchardLinux) and the [Omarchy plugin starter](https://github.com/tcballard/omarchy-plugin-template). [Credits and licences](CREDITS.md).

Turn an Orchard Linux tablet into a landscape keyboard and trackpad for one Omarchy desktop. The iPad draws the controls. The XPS runs applications. Only input events, connection state and three theme colours travel across the network.

## First run

Use a trusted private LAN. The tablet must already be booted into a working graphical Linux session with landscape touch. Confirm the iPad has an actual Wi-Fi route to the laptop. A working SSH connection via USB alone does not establish this. Keep the existing boot and storage arrangements. Do not unplug a USB root filesystem.

Clone as your normal user, or transfer the checkout over an existing trusted connection. Run the checks inside each device’s graphical session.

```sh
git clone https://github.com/tcballard/omarchy-tablet-keyboard.git
cd omarchy-tablet-keyboard
sha256sum -c SHA256SUMS
./bin/check
./bin/open
```

The checksum list detects accidental corruption. It is unsigned. Read the source or rebuild if provenance matters. The launcher picks the receiver on x86-64 and the keyboard on AArch64. For a local look on either machine, run `./bin/open controller --preview`. Preview never opens a connection. Fn + Esc quits preview.

1. On the XPS choose the private Wi-Fi address. Use **Next address** if several interfaces are available. Click **Share**. The host checks Wayland and the Hyprland lock state before opening TCP 47936 on that address.
2. On the iPad enter that address on the numeric keypad. Tap **Connect**. Compare **all five fingerprint groups** directly with the XPS. If anything differs, cancel both sides. Only after a match, enter the eight digits from the XPS and tap **Pair keyboard**. No saved PIN or accounts.
3. Focus a scratch editor on the XPS using the pad. Try typing, then test with a terminal. Keep a way to stop sharing at the XPS. Only pair devices you trust to control the entire unlocked session.
4. To finish, tap **Fn**, then **Esc**. Select **Stop sharing** on the XPS to end the session immediately. Closing the receiver also removes its virtual devices.

The code expires after two minutes or five failed attempts. An individual unpaired connection can wait 45 seconds. An interruption can resume within a 20-second host window. The tablet makes up to five backoff attempts. Lifting all fingers before resuming avoids accidental chords. Pair afresh after closing, locking or a longer loss. Sessions are limited to eight hours.

## Touch controls

| Action | Gesture |
| --- | --- |
| Move and left click | Slide one finger, tap once |
| Right click | Tap with two fingers together |
| Scroll | Slide two fingers together, vertical or horizontal |
| Drag | Tap, then quickly touch nearby and move without lifting |
| Capital or shifted symbol | Tap Shift once, or hold it with another finger. Tap again to unlatch |
| Desktop shortcuts | Hold the Omarchy mark for Super, Ctrl or Alt while pressing another key |
| Switch to the taller keyboard and back | Fn + Space |
| F1–F12 | Fn with 1 through 0, minus or equals |
| Delete | Fn + Backspace |
| UK hash or tilde | Fn with the backslash key, plus Shift for tilde |
| Disconnect | Fn + Esc |

Fn works held or tapped. The Omarchy mark is a key. All on-screen legends assume a UK PC105 map. The compositor can override virtual keymaps. The pad has no palm classifier or pressure input. Multi-finger actions require the device driver to deliver separate contacts. For an initially stuck modifier, stop sharing locally.

## Dependencies and installation

The supplied Linux ELF builds use glibc and dynamically linked Qt 6.8.2. Use a compatible Qt installation with Qt Quick, Qt Quick Window, Qt Network, Wayland platform support, OpenSSL TLS backend and fonts (Noto Sans recommended). The tablet defaults to software Qt Quick rendering. The host also needs /usr/bin/openssl, libwayland-client, libxkbcommon, xkeyboard-config and one Wayland seat advertising both virtual input protocols. Check `hyprctl -j locked` returns a JSON false lock value while unlocked. Sharing fails closed if this check is unavailable. The shell's own lock implementation may require a newer Hyprland. Do not disable the check.

On an Arch-based host, typical package names include qt6-base, qt6-declarative, qt6-wayland, openssl, wayland, libxkbcommon and xkeyboard-config. Use the device's existing package manager to establish what is already present. A minimal Orchard image might lack modules. The archive doesn't ship or install a Qt runtime. The installer does not add system packages, open firewall rules or modify networking. If necessary, allow only the tablet to reach the selected host address on TCP 47936 using your normal local firewall policy. Avoid public Wi-Fi, routed VPN interfaces and port forwarding.

**Optional app and bar integration** — run `./install` after the standalone check. This copies the local architecture and UI into `~/.config/omarchy/plugins/io.github.tcballard.keyboard` and adds a desktop launcher named Omarchy Keyboard under `$XDG_DATA_HOME/applications` (default `~/.local/share/applications`). It refuses to replace existing files. Launch from the menu on systems without a compatible shell. On an Omarchy installation with the plugin CLI, run:

```sh
omarchy plugin validate "$HOME/.config/omarchy/plugins/io.github.tcballard.keyboard"
omarchy-shell shell rescanPlugins
omarchy plugin enable io.github.tcballard.keyboard
omarchy-shell drawerkeyboard open
```

Optional IPC methods are open, close, toggle, status and runtimeVersion. They manage the process launched by the plugin. Use one launcher at a time. The service and bar widget are unverified in a running Omarchy shell. The client and receiver work independently of this wrapper. To uninstall, close the app, disable the plugin if enabled, then remove only that new plugin directory and its io.github.tcballard.keyboard.desktop entry.

## Build and inspect

From a clean copy use a C17-capable compiler, C++17 compiler, make, pkg-config, Qt 6 development headers and moc. The receiver also needs wayland-scanner, Wayland client and xkbcommon development files.

```sh
make -B controller   # native controller only
make -B             # both programs on a desktop
```

Binaries use `libexec/<uname -m>/` relative to the UI. A rebuild changes the packaged checksums. The test target needs Qt Test. Run `./tests/run` for portable checks. See [development](docs/DEVELOPMENT.md), [validation](docs/VALIDATION.md) and [session design](docs/SESSION.md).

GPL-2.0-or-later. Omarchy artwork in ui/omarchy.svg and the redraw in Mark.qml come from OrchardLinux/omarchy-a, boot/artwork/omarchy-logo.svg. The two Wayland protocol XML files are from swaywm/wlroots, protocols/. Their original licence notices are included. Qt and other runtime libraries are external dependencies.
