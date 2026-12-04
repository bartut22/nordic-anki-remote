# Nordic Study Remote

A zero-extra-parts Bluetooth Low Energy keyboard for the **nRF54LM20 DK (PCA10184)**. Use its four physical buttons for Anki or slide presentations, without a companion app or Anki add-on.

## Controls (physical labels, zero-indexed)

| Button | Study (LED 0) | Slides (LED 1) |
|---|---|---|
| 0 | Tap: Reveal / Again (1); hold 1 s: Undo | Right arrow — next |
| 1 | Easy (4), on press | Left arrow — previous |
| 2 | Good (3), on press | B — black screen |
| 3 | Hard (2), on press | Tap: Escape; hold: F5 |

- Study button 0 taps on release; holding it for one second sends Undo immediately, without waiting for release. Releasing after Undo sends nothing.
- Study buttons 1–3 send one keystroke immediately on debounced press, without repeats.
- For all chords, press **button 0 first**, then add the other button(s) before one second elapses. Pressing a rating button first sends its rating immediately and prevents a chord.
- Hold **0 + 3** for one second to switch modes.
- Hold **0 + 1** for one second to cycle Windows/Linux → Apple → Android → Windows/Linux. LED 2 flashes one, two or three times per second for three seconds. Undo sends Ctrl+Z, Cmd+Z or Z.
- Hold **all four**, starting with button 0, for four seconds to disconnect and erase bonds. Forget the remote on the host before re-pairing.
- LED 3 blinks until the connection is encrypted, then stays on. Mode and host profile reset at restart; bonds persist.
- The remote sends keyboard usage codes, not Anki API calls. Numeric rating shortcuts depend on the host app and its settings. AnkiDroid answer actions can reveal the question. Desktop Anki normally ignores 1 on the question side: use the optional adapter below for Reveal / Again. On AnkiMobile, verify or configure the corresponding external keyboard shortcuts.
- Slides retain release-based controls. F5 and B depend on the presentation app.

### Optional desktop Anki adapter

In desktop Anki choose Tools → Add-ons → View Files. Copy the entire `extras/anki_desktop/nordic_remote` folder into the opened add-ons directory and restart Anki. This small adapter binds 1 to reveal the question or rate Again on the answer side. It uses Anki reviewer APIs and has not been tested on an installed Anki instance.

## Build and flash

1. Install nRF Connect for VS Code Extension Pack and nRF Connect SDK **v3.4.1** with the matching toolchain.
2. Clone this repository and open its root folder in VS Code.
3. Add a build configuration targeting `nrf54lm20dk/nrf54lm20b/cpuapp`; select SDK v3.4.1 and build.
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
- [ ] Test chords starting with button 0, immediate ratings, and one-shot Undo.
- [ ] Disconnect mid-gesture and reconnect; verify no stale commands.
- [ ] Power cycle, verify bonded reconnect, then test four-button reset.
- [ ] Measure current before estimating battery life.

## Portable power

The DK is normally powered from either USB connector (J3 or J4). Use a 5 V USB power bank for portable operation with LEDs. Nordic documents a standalone P14 supply (1.7–3.6 V) requiring hardware resistor changes; LEDs and debugger are unavailable in that configuration. Do not connect a bare LiPo directly. See [Nordic power supply guide](https://docs.nordicsemi.com/r/bundle/ug_nrf54lm20_dk/page/ug/nrf54lm20_dk/hw_desription/power_supply.html) and [standalone supply instructions](https://docs.nordicsemi.com/r/bundle/ug_nrf54lm20_dk/page/ug/nrf54lm20_dk/hw_desription/stand_alone_supply.html).

## Scope and status

Initial BLE implementation, not a hardware-validated release. Board target and HID API were checked against Nordic documentation and the SDK v3.2.0 sample. Real-device interoperability and power consumption still need testing. USB HID fallback and battery charging are not implemented. No months-of-battery-life claim. Use the debugger USB port for power during initial testing.

## References

- [Nordic HIDS keyboard sample](https://github.com/nrfconnect/sdk-nrf/tree/v3.2.0/samples/bluetooth/peripheral_hids_keyboard)
- [Nordic board targets](https://nrfconnectdocs.nordicsemi.com/ncs/latest/nrf/app_dev/board_names.html)
- [AnkiDroid keyboard shortcuts](https://docs.ankidroid.org/#keyboard-shortcuts)
- [AnkiMobile study screen](https://docs.ankimobile.net/study-screen.html)
