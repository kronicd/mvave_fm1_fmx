# Using FMX

Fitting the board in an FM-1, programming its RP2354 and using the debug console. Back to the [README](../README.md).

*Not tested on hardware yet. See [`human_todo.md`](../human_todo.md).*

## What it does

- **An m-card, by default.** With stock or m-card firmware, the FM-1 sees an ordinary microSD card on its screen bus,
  as with jvitkauskas's [m-card](https://github.com/jvitkauskas/m-card). Two bus switches keep the card and the
  screen wired to the FM-1, and the RP2354 only listens.
- **More, for firmware that asks.** FM-1 firmware that knows about FMX sends a short "knock" on the screen bus. After
  that it can use:
  - **An RP2354 coprocessor** (an RP2350 with 2 MB flash, 150 MHz, two cores) with **8 MB of PSRAM**.
  - **A microphone** (MEMSensing MSM261DDB019, PDM, decoded to 16-bit by the RP2354), recorded to the card or streamed
    to the FM-1.
  - **The card, on the RP2354's side.** The FM-1 hands the card over. The RP2354 then lists, loads, saves and records
    files, loads audio into PSRAM, edits it (trimming only, for now) and serves it back to the FM-1 to play.
  - **The screen.** The RP2354 can take it over and draw on it, while the FM-1's own drawing still gets through.
- **An expansion port** on a snap-off breakout board: seven spare RP2354 pins (GPIO12–17 and GPIO28/ADC2), plus 3.3 V
  and ground, on labelled 2.54 mm holes. A short flat cable joins it to the main board. The breakout also has a
  **3.5 mm line-in**, fitted except for the jack. Its passives are already wired to the ADC. Solder on the jack
  (HC-PJ-313D, LCSC C7501802) for a mono, lo-fi input, or lift the passives off and build something else there.
- **A USB tab** for programming and debugging. It snaps off, and a flat cable joins it to the board inside the
  FM-1. It has a USB-A plug made from the board's own edge, BOOTSEL and RESET buttons, a debug console, and an
  optional USB drive view of the card (off by default).

## Fitting it

The board sits on the back of the FM-1 mainboard in a printed tray (`hardware/tray/sd-mic-tray.scad`: Optimist's tray
plus a sound channel for the mic), like Optimist's SD board:

1. Unplug the screen's flex cable from the FM-1's J12 and plug it into the board's **J3** (the upper socket).
2. Join the FM-1's J12 to the board's **J2** (the lower socket) with a short 10-way 0.5 mm flat cable, as for
   m-card.
3. Put a microSD card in the board's slot.

Two things are still to check on a real board: the fit (the neck is wider than Optimist's) and the power from
J12. See [`human_todo.md`](../human_todo.md).

## Programming the RP2354

1. Snap off the USB tab. Join its socket J5 to the board's J6 with a short, straight 10-way 0.5 mm flat cable:
   same-side contacts (type A), lying flat. A twisted or opposite-side cable swaps the pins.
2. Plug the tab into a computer's USB-A port. Put a 0.5 mm shim (plastic or Kapton) on the back of the plug so it
   fits snugly.
3. Hold **BOOT**, tap **RESET**, and copy `fmx_addon.uf2` to the drive that appears. On a running board,
   `picotool load -x -f fmx_addon.uf2` does the same without the buttons.

Programming works with the FM-1 on or off, or with the board out of the FM-1. With USB in, the board runs from the
tab alone and nothing reaches the FM-1's supply.

Plugging or pulling the tab while the FM-1 runs dips the board's supply for a few ms. If the RP2354 is writing the
card at that moment, its SD driver waits for the supply, re-initialises the card and rewrites from the failed block
(`SD_RECOVER_TRIES`, `firmware/addon/src/sd_spi.h`). Avoid doing it during a write anyway.

## The debug console

The board appears as a USB serial port. The same console is on UART0 at 115,200 baud, on test pads TP16 (TX) and
TP17 (RX) on the board's back.

Single-key commands: `s` status, `k` card, `l` list the card, `u` USB drive on/off, `p` PSRAM test, `m` mic,
`h` help. The full list is in [`firmware/addon/README.md`](../firmware/addon/README.md).

The **USB drive** shows the card to the computer. It works only after FM-1 firmware has handed the card to the
RP2354 and you have pressed `u`. It is off by default, so a computer plugged in for debugging never takes the card or
writes files to it.

