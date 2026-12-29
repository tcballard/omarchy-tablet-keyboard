# Compare Blood and optimised C++ on Orchard Linux

This experiment compares two builds of the same tablet controller. The XPS runs the unchanged v0.0.1 receiver from PR #4 throughout. Both controllers use the same QML, Qt Quick software renderer, TLS, key layout and timing limits. Blood 0.0.26 handles the wire protocol and session decisions. The optimised C++17 build uses fixed buffers with to_chars/from_chars and retains Qt for session replies. The regular launcher and installer still use the original binaries.

## Install alongside the existing keyboard

1. On the XPS check out this PR in a separate directory. Run `sha256sum -c SHA256SUMS`, `./ab/run verify` and `./tests/run`. The hashes check file integrity and are unsigned.
2. Identify the already booted iPad mini 4 running Orchard Linux, its existing trusted SSH connection and its desktop user. Keep its boot, partitions, USB filesystem and existing plugin intact. Create a fresh private user directory with `mktemp -d "$HOME/omarchy-keyboard-ab.XXXXXX"`. Transfer **ab/** and **ui/** from this checkout together into that directory, preserving executable modes. Keep the directory for subsequent runs. Run the following commands from inside it.
3. Run `./ab/run verify`. Confirm `uname -m` is aarch64. Use `ldd` on the four verified binaries under ab/blood and ab/fast to identify missing dependencies. Builds use glibc, Qt 6.8.2 with Qt Quick, Qt Network, Wayland and OpenSSL. See [dependencies](../README.md#dependencies-and-installation). No Blood compiler or Python is needed on the iPad. Use the graphical session's actual user, XDG_RUNTIME_DIR and WAYLAND_DISPLAY for live tests. Never run the app as root.

## Local comparison

Run `./ab/run bench` on the iPad. It needs no receiver or live display. Record the output on the XPS. It first tests both adapters, then alternates Blood, fast C++, fast C++, Blood six times. Each process verifies 20,000 frames before timing 500,000 events. The four output fields are backend, mean ns/event, process peak RSS in KiB and checksum. Only compare complete, matching runs. Lower ns/event is better. Report medians and ranges across runs. The process includes a sender and decoder, validation and a common Qt copy. This is CPU work on the iPad, independent of the display and network. CPU frequency, thermal state and other workloads affect it.

## Paired comparison

- On the XPS run `./bin/check host` and `./bin/open host` from the checkout. Confirm an unlocked Hyprland session. Select the private Wi-Fi address and press Share. Confirm that packets from the iPad to that address actually use Wi-Fi. USB can stay attached for SSH.
- On the iPad run `./ab/run blood` or `./ab/run fast`. Compare all fingerprint groups on the two displays before entering the one-time code. Do not capture pairing codes, screenshots of pairing or typed content. Use a disposable text editor and keep local control of Stop sharing. Stop if the desktop lock check fails.
- Use the same Blood, fast, fast, Blood order with a fresh pairing each time. Hold network, brightness, rendering scale, power and workload steady. Each block of 256 normal heartbeat replies prints median and p95 round-trip time in milliseconds, average process CPU as a percentage of one core and current RSS. Allow one block for warm-up, then capture two or more complete blocks per workload. At 65 ms intervals a block takes about 17 seconds. Repeat the same typing, Shift, pointer drag and two-finger scroll sequence under both builds. Record interruptions and lost input separately. Stop with Fn + Esc, close the controller and stop sharing before the next run.
- Compare like-for-like blocks and count failed or incomplete runs. Heartbeat RTT includes scheduling and TLS. It cannot measure finger-to-screen latency. If either build drops a session, keep the failure in the report. Check held input releases on disconnect and the receiver stops sharing on lock. Save measurements and versions on the XPS. Leave the original plugin enabled or disabled as you found it.

## Rebuild and verify

The prebuilt ARM64 files are stripped Linux binaries for this experiment. Sources are in native/, blood/ and tests/wire.cpp. The Blood static library uses a generic CPU target for the A8. For cross-builds use an ARM64 C++ toolchain, matching Qt sysroot, host moc and `ARCH=aarch64 BLOOD_FLAGS="--target linux-arm64"` with matching pkg-config paths. The shipped binaries used GCC 14, Qt 6.8.2 and Blood 0.0.26 with Clang 19. Blood runtime notices are in ab/notices/. The library is linked into the program.

For native development on the XPS with the [normal build dependencies](../README.md#build-and-inspect) and Blood 0.0.26 on PATH, run

```sh
make BACKEND=fast all tests wire-test
make BACKEND=blood all tests wire-test
make bench
KEYBOARD_TEST_DIR=out/fast-x86_64 LAB_RTT=1 python3 tests/integration.py
KEYBOARD_TEST_DIR=out/x86_64 LAB_RTT=1 python3 tests/integration.py
```

The desktop integration test expects Sway, Foot and Qt Test in a disposable session. Its simulated lock and synthetic touches are only for testing. The standard desktop benchmark includes the original Qt baseline. Only the dedicated ARM64 comparison uses the two shipped alternatives. The XPS binaries built by make go in out/fast-x86_64 and out/x86_64. Neither the integration drivers nor the normal installer are needed to run the tablet comparison.
