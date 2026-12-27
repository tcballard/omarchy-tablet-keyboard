# Session design

The controller is a native Qt Quick client. A C++ QQuickItem tracks simultaneous contact IDs. A contact starting on a key keeps that key until release. A contact starting inside the pad belongs to the pad. Key transitions go immediately. The pad accumulates relative movement and batches it at a nominal 12 ms interval. A second contact selects scrolling and a third suppresses further motion until lifted. A thumb on the space bar can coexist with a moving pointer. Synthetic mouse duplication is prevented by accepting the touch sequence.

The receiver binds the selected private IPv4 address after an explicit Share. It opens a separate Wayland client connection, uses zwp_virtual_keyboard_manager_v1 with an xkbcommon GB keymap and zwlr_virtual_pointer_manager_v1 on the single advertised seat. It recomputes modifiers and tracks depressed keys and buttons. It requests no root privileges, input groups, uinput, system service or boot changes. No screen or clipboard data crosses this connection. A paired controller can perform actions the desktop user could perform, including launching commands via keyboard shortcuts.

## Trust boundary

- Qt TLS 1.3 with a new self-signed RSA certificate at each Share. The key is created in a private temporary directory by OpenSSL and the files are removed after startup. No public CA validation. Compare the 80-bit prefix of the SHA-256 certificate fingerprint on both devices before typing the one-time code. Skipping the check risks exposing the code to an impostor.
- Pairing requires the random eight-digit code. A returning connection proves a random 256-bit session token after the tablet verifies the full pinned SHA-256 certificate digest. Only one live tablet. The token is held in memory for this session. Neither program logs typed content or writes a pairing database. No sharing of credentials with other Omarchy services. No mDNS or external account.
- The receiver rechecks the current user's Hyprland lock status before accepting input batches and on a timer. This is a best-effort user-space safeguard. There can be a race between checking the lock state and the compositor consuming an event. Do not use it as a security boundary on a shared machine. Stop sharing before leaving. This prototype has not had a security audit.
- On a disconnect the receiver releases depressed keys and buttons and resets the modifier mask. A 65 ms heartbeat checks for a silent link. A 280 ms silence threshold is evaluated on reads and timer ticks, subject to event-loop scheduling. The client drops the link on a missing reply beyond 650 ms. No events are replayed after reconnect. A long host stall, lock, unknown lock state or session expiry ends sharing. Loss of controller focus requests an explicit disconnect.
- The host sends only an 18-hex-digit RGB triple from background, foreground and accent in ~/.local/state/omarchy/current/theme/colors.toml. It checks roughly every 1.4 seconds. Missing or unsupported values select Tokyo Night. The tablet interpolates its surfaces. Custom palettes still need visual contrast checks.

## Protocol 0.0.1

TLS on TCP 47936. ASCII lines terminated by LF. Initial request 'pair <digits>' or 'resume <token>'. Host replies 'ready <token> <colours-or-dash>'. Subsequent client lines contain sequence, operation and two signed decimal arguments separated by spaces. Sequence starts at one on every connection. Host replies 'ok' to heartbeats and pushes 'theme <colours-or-dash>'. Bounds and sequence errors disconnect the current stream. No remote shell or text execution endpoint.

| Operation | First argument | Second argument |
| --- | --- | --- |
| k | accepted evdev key | 1 down, 0 up |
| b | 0 left, 1 right | 1 down, 0 up |
| m | relative x | relative y |
| s | scroll x | scroll y, both zero to stop |
| h | 0 | 0, heartbeat |
| r | 0 | 0, release all |
| q | 0 | 0, end sharing |
