# Developing for FMX

How to use FMX from FM-1 firmware, and how to build the RP2354's own firmware. Back to the [README](../README.md).

## FM-1 firmware developers

FM-1 firmware talks to FMX over the existing screen bus, using the screen driver it already has. No other wiring is
needed. The client library is plain C99 with no dependencies:

| File | What |
|---|---|
| [`firmware/common/fmx_proto.h`](../firmware/common/fmx_proto.h) | The protocol: the knock, the ops, the reply formats |
| [`firmware/common/fmx_client.h`](../firmware/common/fmx_client.h) / `.c` | The calls your firmware makes, through five small hooks into your screen driver |
| [`firmware/common/examples/`](../firmware/common/examples/) | Worked examples: the mic (`mic_example.c`), the card hand-over and files (`card_example.c`), and loading, trimming and playing audio from PSRAM (`edit_example.c`) |
| [`firmware/fm1-test/`](../firmware/fm1-test/) | A complete fm1-base firmware that uses the client: a test of each function, for bring-up |

[`firmware/common/README.md`](../firmware/common/README.md) explains the hooks and the rules. The main ones:

- **Detect it first.** `fmx_open` knocks and checks the reply. If it returns 0, the board is a plain m-card (or
  absent): carry on as before.
- **Keep the lease.** The knock lasts 1 s from the last call. Send a call, or `fmx_keepalive`, at least every 250 ms.
  If your firmware resets or goes quiet, the board reverts to a plain m-card.
- **Talk slowly.** The knock and every call run at 10 MHz or less, not the screen's usual 60 MHz. The client does this
  through a `slow` hook you supply.
- **Hand the card over cleanly.** Unmount your own filesystem, call `fmx_card(1)`, use the RP2354's file calls, then
  call `fmx_card(0)` and `fmx_card_wait()` before you mount again. The RP2354 never hands the card back mid-write.
- **Main loop only.** These are screen-bus transfers. Never call them from an interrupt.
- **Wait for the display.** After `fmx_display(1)` or `(0)`, call `fmx_display_wait()` before drawing. The screen
  switch only moves between transfers, after the RP2354's fills are out.
- **Free PSRAM at start-up.** The RP2354 keeps PSRAM across your firmware's reset, so call `fmx_psram_reset` after
  `fmx_open`. Your `data` hook must accept up to 136 bytes in one call (the largest op).

Any FM-1 firmware with a screen driver can use FMX. `mic_example.c` has the hooks for fm1-base (with felucca-bsp's
SPI helpers). No released FM-1 firmware uses FMX yet.

## RP2354 firmware developers

The board's firmware is in [`firmware/addon/`](../firmware/addon/README.md). It covers the bus listener and protocol,
the mic, the screen, an SD card driver with FatFs, the PSRAM driver, and USB (console, drive and picotool reset).

```sh
git clone --recursive https://github.com/kronicd/mvave_fm1_fmx.git
cd mvave_fm1_fmx
sh .toolchain/fetch.sh             # once: Arm GCC, the Pico SDK, picotool, ... into .toolchain/ (macOS or Linux, x86_64)
firmware/addon/build.sh            # -> firmware/addon/build/fmx_addon.uf2
firmware/addon/build.sh pico2      # the same for a Pico 2 wired up for bring-up (no PSRAM)
make -C firmware/addon/tests check # host tests: the protocol, PIO, mic, SD card, FatFs, PSRAM (not the firmware build);
                                   # fails if any suite fails or is skipped
```

The build and the tests are separate, so run both. Details and troubleshooting are in
[Build and test](../firmware/addon/README.md#build-and-test).

Pin assignments are in [`firmware/addon/src/pins.h`](../firmware/addon/src/pins.h). The expansion port's pins are
free for your own use.

## What's where in the repo

| Path | What |
|---|---|
| [`docs/FINDINGS.md`](FINDINGS.md) | What community reverse engineering has found about the FM-1's hardware. There is no public FM-1 schematic. |
| [`docs/fm1_to_rp2350_offload_considerations.md`](fm1_to_rp2350_offload_considerations.md) | A design note (not built): FM-1 firmware sends code to the RP2354 to run, in a sandbox |
| `docs/fm1-board/` | Photos of the FM-1's board, J12's pinout and case measurements |
| `docs/soc-ac791n/` | Documents for the FM-1's SoC, the JieLi AC7911B |
| [`docs/parts/`](parts/README.md) | Datasheets for the board's parts, each with its source |
| `hardware/tray/` | The printed tray, with the mic's sound channel (OpenSCAD; not yet printed) |
| `refs/` | Copies of the community FM-1 projects FMX builds on (fetch with `sh refs/fetch.sh`; see [`refs/README.md`](../refs/README.md)) |
| [`CREDITS.md`](../CREDITS.md) | Designs, footprints, 3D models and documents from others, with licences |

