# FMX test firmware (FM-1 side)

An [fm1-base](https://github.com/charlesvestal/fm1-base) firmware for the FM-1 that runs each of the addon's functions
through `firmware/common/fmx_client.c` and shows the result on the screen. It is for bring-up of the FMX board in a
real FM-1, with the RP2354 running `firmware/addon/`.

**Status:** builds, and runs in fm1-base's host simulator (which has no addon, so every test reports that). Not run on
an FM-1.

## The tests

Turn the SELECT encoder (or press OCT- / OCT+) to pick a test, and press PLAY to run it. USB MIDI notes do the same:
60 PLAY, 62 down, 64 up. Each test shows OK, FAIL or SEE (look at the board or the screen yourself), and three lines of
detail under the list.

| Test | What it does | Pass |
|---|---|---|
| ID | Knock, then `FMX_OP_ID`. Runs once at start | The magic and protocol version match. Shows the firmware version, the caps, the mic rate and the card-detect state |
| LED | `FMX_OP_LED`: off, on, blink, one step per PLAY | Look at the board's LED |
| MIC | Starts the mic (gain 2). A level meter (peak over about 0.1 s), samples read, samples lost. PLAY again stops it | OK if samples came and none were lost |
| DISPLAY | Gives the panel to the RP2354. It draws a blue and a red bar, the FM-1 draws a line of text through it, there are 2 s to look, then the panel comes back | SEE: check the bars and the text, and that the normal screen returns |
| FM-1 CARD | The card on the FM-1's side, as on an m-card: started, `FMXTEST.BIN` (64 KiB pattern) written and read back. Shows the size, the clock and the error counters | The file reads back the same |
| HAND-OVER | FM-1 CARD's write, then: unmount, `FMX_OP_CARD 1`, the RP2354's FatFs up, LIST the root, LOAD `FMXTEST.BIN` into PSRAM and check it, MEM_WRITE 128 bytes and read them back, SAVE as `FMXSAVE.BIN`, record 2 s of mic to `FMXREC.WAV`, `FMX_OP_CARD 0`, wait for the hand-back, mount again on the FM-1 | `FMXSAVE.BIN` matches (with the 128 changed bytes), `FMXREC.WAV`'s size matches the samples recorded, the PSRAM still holds the file, no samples lost |
| LEASE | Sends nothing for 1.5 s | The addon stops answering (the knock is forgotten), then answers a new knock |

Between tests the firmware keeps the lease with a keepalive every 200 ms.

Suggested order on a new board: ID, LED, FM-1 CARD (the m-card path), MIC, DISPLAY, HAND-OVER, LEASE. If ID fails,
check with the addon's USB console (`s`, `t`) whether the knock arrived.

## Build

The FM-1 toolchain is JieLi's (Linux x86-64; on macOS fm1-base runs it in Docker). See fm1-base's README for the
toolchain and the three AC79 SDK files.

```sh
sh firmware/fm1-test/fetch.sh          # fm1-base and felucca-bsp at the pinned commits, into firmware/fm1-base/ (not committed)
export JIELI_TOOLCHAIN=...             # JieLi's toolchain
export AC79_SDK=...                    # the AC79 SDK files
export PYTHON=...                      # a python3 with Pillow, if fm1-base has no .venv
firmware/fm1-test/build.sh             # -> firmware/fm1-test/app/build/fmxtest.fwsc
```

The host simulator (no toolchain needed):

```sh
firmware/fm1-test/build.sh --host
firmware/fm1-test/app/build/host/fmxtest_host firmware/fm1-test/app/tests/host.txt firmware/fm1-test/app/build/host
```

Install `fmxtest.fwsc` like any fm1-base firmware: fm1-base's `tools/fm1_install.py`, its web installer, or
m-bootloader's MIDI mode. The package identity is `FM-1_7700`.

## Layout

| Path | What |
|---|---|
| `app/app.c`, `app/app.h` | The app: the six `fmx_io_t` hooks on fm1-base's `lcd.c` and felucca-bsp's SPI1 helpers (as `firmware/common/examples/mic_example.c`), and the tests |
| `app/fm1.toml` | fm1-base's build settings: `sd = true`, no audio, `firmware/common` on the include path |
| `app/inc/string.h` | `memset`, `memcpy`, `memcmp` and `strlen` for `fmx_client.c`: the toolchain has no libc headers |
| `app/tests/host.txt` | The host simulator's script |
| `fetch.sh`, `build.sh` | Fetch fm1-base (pinned), build |

## Things to know

- The hooks differ from `mic_example.c` in two ways. The panel's own clock is fm1-base's `lcd_baud_run` (slower on newer
  FM-1s with `lcd_slow_newer`), not `LCD_BAUD`. During DISPLAY, `lcd_baud_run` is set to the slow clock, because fm1-base's SD
  driver restores `lcd_baud_run` at the end of every card session.
- The delay hook feeds the watchdog every 100 ms, because the long tests (DISPLAY, HAND-OVER, LEASE) block the main
  loop for up to a few seconds.
- The tests block the main loop while they run, so the screen doesn't update until each one finishes.
