# Validation · 27 December 2026

## What ran

Built Linux x86-64 receiver and controller plus AArch64 controller with Qt 6.8.2, software rendering. The ARM build was cross-compiled with GCC 14 and run under qemu-aarch64. The production binaries were started offscreen. No touchscreen, Wi-Fi radio or GPU was available.

Two final end-to-end runs used the real controller UI with synthetic Qt touch contacts, one x86-64 at 2048 × 1536 and one emulated ARM64 at 1024 × 768 logical pixels. Both connected over TLS on loopback to an x86-64 test build of the receiver. Both completed. The test-only receiver enables loopback and uses a file-backed lock signal in place of Hyprland IPC. An isolated Sway 1.10.1 desktop received the actual virtual Wayland devices. The sandbox used inherited Wayland socket pairs and a headless Sway adapter. Foot ran a fixed shell read, never evaluating the input. Qt window captures and a grim compositor capture are under captures/. The certificate in the comparison capture expired with that run.

| Check | Observed |
| --- | --- |
| Wrong code | TLS connection dropped without admission |
| Correct pairing | UI keypad, fingerprint equality and one-time code accepted |
| Keyboard | Both terminals received exactly “Hello from Omarchy Keyboard” and Return, including a held two-contact Shift chord and tapped Shift |
| Layout | Checked Fn latch, keyboard-only mode, then restored integrated pad |
| Pointer | Wayland trace showed motion, left and right button press/release, finger scroll and stop |
| Live palette | Loaded a test light palette with teal accent from the host while connected |
| Silent client | Held Ctrl and left button, paused heartbeat, observed both released, then resumed with the same token |
| Invalid sequence | Connection dropped and authenticated resume succeeded |
| Simulated lock | Receiver returned to idle and closed input devices |
| Packaging | User-local install in a disposable home, second install refused, desktop preview launched. Preflight rejected a session without Hyprland |

The release includes selected event traces for these synthetic runs. No pairing secrets are included. Software rendering and concurrent compilation caused a timeout in an earlier stress run. An early Shift timing bug and a mixed-axis scroll problem were fixed before the final runs. Expect occasional reconnects under load until hardware timing is measured. No claim about end-to-end latency, reliability, startup time or physical typing comfort.

## Repeating the test

Use a development copy on a Linux desktop with Qt Test, Sway, Foot and Python 3. Run `make tests` then `python3 tests/integration.py`. That wrapper starts a disposable headless compositor via standard Wayland sockets. The sandbox used the same C++ drivers with inherited socket pairs instead of that standard launcher. The normal-socket Python wrapper was syntax checked only. Never start a test receiver on a personal seat. Only production binaries are distributed. Test drivers are source only.

## First hardware session

1. Keep the current Orchard boot and root filesystem intact. Check landscape touch and an actual Wi-Fi route in the running iPad session. Confirm a second independent contact is reported. Check the laptop and tablet can reach each other on a trusted LAN without client isolation.
2. Run bin/check in each graphical session. Verify the XPS reports an unlocked Hyprland session, both Wayland protocols and one seat. Test the app directly before enabling the optional Quickshell plugin.
3. Open a blank editor. Pair using the UI. Verify each group of the fingerprint. Type text, UK symbols including £ and @, backspace and Enter. Check Ctrl+A and a workspace shortcut. Try held and tapped Shift. Record missed taps and edge accuracy.
4. Verify clicks, double tap, tap then drag, scroll direction in a long document and both layout switches. Check the interaction between typing and resting a palm on the glass. Change an Omarchy theme.
5. Disconnect the controller while holding a modifier in the scratch editor. Confirm immediate usable local input, release on timeout and no replay after reconnect. Test lock and unlock with the local laptop keyboard. Expect sharing to stop and a new pairing to be required. Stop if the lock check fails.
6. Measure input response with a high-frame-rate camera during idle and CPU load. Compare controller software rendering cost at normal output scale. Record device model, OS, Qt, compositor and touch driver versions. Do not record pairing codes. Verify plugin validation, enable/disable, bar access and no interference with other paired devices separately.
