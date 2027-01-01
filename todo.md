# TODO

The work list for the switching design on `main` ([`DESIGN.md`](hardware/sd-mic-board/DESIGN.md)). The jobs that need a
person (hands, a real FM-1, the JLCPCB account) are in [`human_todo.md`](human_todo.md). The earlier design's list (the
RP2354 as an SD card: core 1's timing, the DMA bus path, the SPI-target PIO) is on the `pre-switching` branch.

## State (2026-12-30)

- **Board:** the schematic is ERC-clean. The board is placed, hand-edited and routed, with the fixes from issues #1-#5.
  DRC on the saved board shows no errors and nothing unconnected, and `fab.sh`'s checks pass. Part rotations were
  checked in JLCPCB's preview, except L1 (out of stock). KiCad look-overs are done (2026-12-27 and 2026-12-29, when USB
  D- was re-routed away from under L1). Bare-FM-1 measurements are done: J12-7 is stiff to 119 mA, and the neck and
  head fit. A 1:1 paper print fits in the case. U8 and U9 (TMUX1574) were out of stock on 2026-12-29, so recheck before
  ordering. **Ordered 2027-01-01** (5 boards, Economic assembly; fab files in commit `cb64d8b`). Not yet received.
- **RP2354 firmware:** builds for the board and for a Pico 2. Host tests pass: the protocol engine against the FM-1's
  client and sample code, the PIO programs (in epio), the mic, the SD driver, storage and FatFs, the PSRAM setup, and
  the panel. `make -C firmware/addon/tests check` was re-run on 2026-12-30: all suites ran, none skipped. Nothing has
  run on hardware. The Pico 2 stage is skipped, so the first run will be on the board.
- **FM-1 firmware:** `firmware/common/` has the client and examples. `firmware/fm1-test/` is an fm1-base test firmware
  that runs each function (ID, LED, mic, display, the card on both sides, the hand-over, the lease): builds, runs in
  fm1-base's host simulator, not run on an FM-1.

## The board

- [x] Route it, DRC clean, commit.
- [x] Review the routed board (`human_todo.md`, section 1).
- [x] Order (`human_todo.md`, section 3): placed 2027-01-01.
- [ ] Check against the real boards (`human_todo.md`, section 2).
- [ ] Optional: probe pads on the four host lines (J12-2 to -5), as m-accelerator's D0.2 has, for bring-up with a
      logic analyser.

## RP2354 firmware (`firmware/addon/`)

- [x] PSRAM: QMI chip select 1 on GPIO8 at 75 MHz, with a self-test over the whole 8 MB (host tested).
- [x] The card on the RP2354's side (SPI1): our SD driver, FatFs, the USB drive and the FM-1's storage jobs (host
      tested).
- [x] `lcd_bus.pio` run cycle by cycle on the host (epio, `tests/pio/lcd_bus.c`).
- [ ] Audio back to the FM-1: S/PDIF out on GPIO19 (PC7, through R6), in PIO. The FM-1 side needs to receive it.
- [ ] Display mode beyond pass-through and fills (sprites, text, a frame buffer). Needs a design.

## Working with m-accelerator (jvitkauskas)

He is happy to use this board if it supports his capabilities, and on paper it does. The comparison (2026-12-14): host
link on the same four lines, S/PDIF on PC7, PSRAM, the card on SPI1, the LCD on SPI0. To agree with him:

- [ ] One discovery and handoff protocol. Ours is `firmware/common/fmx_proto.h` (the knock and ops F0h..F9h, FBh). His
      is his bench formats and a proposed ownership handoff.
- [ ] The supervisor / companion-program model (his `docs/apps.md`): a supervisor in the RP2354's flash, with
      companions loaded into SRAM from SPI or the card.
- [ ] A pin map for his companion programs: our `firmware/addon/src/pins.h` against his D0.2 names.
- [ ] The power difference. His Pico runs from its own USB; ours runs from J12-7 (see the measurement in
      `human_todo.md`).

## Bring-up (needs hardware)

The Pico 2 stage (`firmware/addon/build.sh pico2`, pins in `firmware/addon/src/pins.h`) is optional and was skipped on
2026-12-30. Bring-up starts on the board:

- [ ] m-card mode with stock firmware and m-card firmware: the display and card work with the RP2354 idle, blank, and
      held in reset.
- [ ] The knock and the ops from FM-1 firmware, with the bus at the FM-1's clocks (12 MHz on the card path).
- [ ] The switches: SEL_LCD / SEL_SD handovers with the bus idle, and back.
- [ ] The mic: real samples, PDM timing at 2.8 MHz, R40 on SD.
- [ ] Card-detect polarity: `CARD_DET_PRESENT_LEVEL` against the TF-01A socket.
- [ ] Power: current on J12-7, idle and with the card writing (`human_todo.md`).
- [ ] The 2 ms crystal wait (`boards/fmx_addon.h`): clean starts at power-up on several units, cold and warm.
- [ ] J12 pins 6, 8 and 9: still unprobed (passed through to the LCD).

## Before each commit

- [ ] If the firmware changed: `make -B -s -C firmware/addon/tests`, `firmware/addon/build.sh` and
      `firmware/addon/build.sh pico2`.
- [ ] If `netlist.py` or `layout.py` changed: `python3 hardware/tools/make_schematic.py hardware/sd-mic-board` and
      `hardware/tools/erc.sh hardware/sd-mic-board` (one expected warning, on 3V3_FM1).
- [ ] If the board or schematic changed: `hardware/tools/fab.sh hardware/sd-mic-board` (ERC, DRC on the saved board,
      `board_checks.py`, the Gerber check), then commit `fab/`. The pre-push hook checks it.
- [ ] If anything on a power path changed: `sh hardware/sd-mic-board/sim/run_all.sh` (ngspice, about 5 min).
- [ ] `git push` (`GIT_SSH_COMMAND='ssh -o BatchMode=yes' git push`).
