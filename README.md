# Nordic Study Remote

A zero-extra-parts Bluetooth Low Energy keyboard for the **nRF54LM20 DK (PCA10184)**. Use its four physical buttons for Anki or slide presentations, without a companion app or Anki add-on.

## Controls

| Button | Study (LED 1) | Slides (LED 2) |
|---|---|---|
| 1 | Space — reveal / Good | Right arrow — next |
| 2 | 1 — Again | Left arrow — previous |
| 3 | Tap: 2 — Hard; hold: 4 — Easy | B — black screen |
| 4 | Undo (host-specific) | Tap: Escape; hold: F5 |

- Hold **1 + 4** for at least one second to change mode.
- Hold **2 + 3** for at least one second to cycle Windows/Linux → Apple → Android → Windows/Linux. LED 3 flashes one, two or three times per second for three seconds respectively. Undo sends Ctrl+Z, Cmd+Z or Z. Default is Windows/Linux.
- Hold **all four** for at least four seconds to disconnect and erase Bluetooth bonds. Press all four before a two-button chord completes. Also forget the keyboard in host settings before re-pairing.
- LED 4 blinks while disconnected or not yet encrypted, and stays on for an encrypted connection. It does not guarantee the host has subscribed to reports.
- Single actions fire on release. A long press is 650 ms. Chords suppress individual keys. Mode and host profile reset on restart; bonds persist.
- Number keys select numbered answer buttons, whose meaning can vary when fewer than four are shown. The remote cannot observe the card side.
- F5 starts PowerPoint for Windows; other slide apps may require starting from their own UI. Black screen and Escape depend on app and focus.

## Build and flash

1. Install nRF Connect for VS Code Extension Pack and nRF Connect SDK **v3.2.1** with the matching toolchain.
2. Clone this repository and open its root folder in VS Code.
3. Add a build configuration targeting `nrf54lm20dk/nrf54lm20b/cpuapp`; select SDK v3.2.1 and build.
4. Plug the board's **DEBUGGER USB** connector into the PC, power it on and click Flash.
5. Pair with **Nordic Study Remote** in Bluetooth settings. If it is connected to another host, disconnect that host or turn its Bluetooth off. Up to three bond records are configured; one active connection at a time.

Alternatively, in the matching SDK terminal at the repository root:

```sh
west build -p always -b nrf54lm20dk/nrf54lm20b/cpuapp .
west flash
```

## Architecture

- Nordic DK library handles physical button scanning and debounce. A bounded event queue separates the callback from HID transmission.
- `src/controls.c`: independent timestamp-based gesture state machine, with overlapping and interrupted chord suppression.
- `src/main.c`: standard eight-byte keyboard reports with Nordic's HID service, boot/report protocol handling, encrypted bonded connections, advertising and status LEDs.
- Actions send key-down and zeroed key-up reports. Failed release is retried; persistent failure triggers disconnect. No commands are replayed across connection changes.
- Pairing uses Bluetooth Just Works (encrypted, not MITM-authenticated). Pair only in a trusted environment; advertising is open while disconnected.

## Tests

Without SDK or DK, on a system with a C compiler:

```sh
cc -std=c11 -Wall -Wextra -Werror src/controls.c tests/test_controls.c -o controls-tests
./controls-tests
```

GitHub Actions is configured to run the host tests and build firmware using the pinned Nordic toolchain. Check the Actions tab for actual results and, if successful, firmware artifacts.

Hardware acceptance checklist:

- [ ] Build and flash on the nRF54LM20B DK.
- [ ] Pair on Windows and test each key in a disposable text editor, then Anki.
- [ ] Pair on Android and iPadOS; select the correct host profile; test Undo in a disposable deck.
- [ ] Test next, previous, black screen and Escape.
- [ ] Test staggered and interrupted chords; verify no accidental ratings.
- [ ] Disconnect mid-gesture and reconnect; verify no stale commands.
- [ ] Power cycle, verify bonded reconnect, then test four-button reset.
- [ ] Measure current before estimating battery life.

## Scope and status

Initial BLE implementation, not a hardware-validated release. Board target and HID API were checked against Nordic documentation and the SDK v3.2.0 sample. Real-device interoperability and power consumption still need testing. USB HID fallback and battery charging are not implemented. No months-of-battery-life claim. Use the debugger USB port for power during initial testing.

## References

- [Nordic HIDS keyboard sample](https://github.com/nrfconnect/sdk-nrf/tree/v3.2.0/samples/bluetooth/peripheral_hids_keyboard)
- [Nordic board targets](https://nrfconnectdocs.nordicsemi.com/ncs/latest/nrf/app_dev/board_names.html)
- [AnkiDroid keyboard shortcuts](https://docs.ankidroid.org/#keyboard-shortcuts)
- [AnkiMobile study screen](https://docs.ankimobile.net/study-screen.html)
