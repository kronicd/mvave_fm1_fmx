# Before ordering the boards

Only the jobs that need a person: hands, eyes, a real FM-1 or your JLCPCB account. Do them in order. The full work
list is [`todo.md`](todo.md).

## 1. Finish the board in KiCad

The board is placed, hand-edited and routed. How it was routed, and how not to export for Freerouting, is in "Changing the PCB"
section of [`hardware/sd-mic-board/README.md`](hardware/sd-mic-board/README.md).

Done:

- Routed (Freerouting, then hand fixes). DRC on the saved board: no errors, nothing unconnected, and a handful of
  expected warnings (narrow copper between Raspberry Pi's paired vias, silk, J10's footprint without paste; see the
  hardware README).
- Two layout spots looked over in KiCad:
  - **C16 and the tracks under U3's bottom edge** (RUN, GPIO16-18, IOVDD): OK. Gaps measure 0.12 to 0.15 mm
    (board minimum 0.127 mm) and nothing touches.
  - **USB D+ / D- next to L1** (the core regulator's inductor and switching node). D- ran under L1 on B.Cu, so it was
    re-routed by hand. Nothing runs under L1 now, but both lines still run along it at 0.2 to 0.5 mm. Accepted: USB is
    only for programming, and the first board's enumeration test is the check. If it doesn't enumerate, look here
    first.
- Fixed the Q3 / Q4 ideal-diode latch (it fed a switched-off FM-1 through J12-7) with the USB tab's Q5 and R71. See
  [`DESIGN.md`](hardware/sd-mic-board/DESIGN.md), "The Q3 / Q4 latch, and its fix"; `sim/fm1_diode.sh` checks it.
- Fixed USB unplug with the FM-1 on: D5 (Schottky, J4 VBUS to U7's input), R73 (U7's output to GND, 2.2k; it was 100k,
  which dipped the rail for ~180 ms instead of ~5 ms), and U6 pin 5 left open. Simulated by `sim/usb_unplug.sh`,
  `sim/usb_boot_nohost.sh` and `sim/power_events.sh`. The bench check is in section 2.
- Supply runs widened: `3V3_FB`, `SD_VDD` and `TAB_VBUS_IN` are in the 0.3 mm Power netclass. `SD_VDD` is 0.3 mm all the
  way into J1.4, with a 0.15 mm neck at J1's pads.
- Inner planes on the snap-off boards: TAB_GND on the tab, BRK_GND / BRK_3V3 on the breakout.
- XOUT shortened: U3 pin 22 to R11 is 11.0 mm with 2 vias. C50 / C51 sit 2.5 mm and 1.6 mm of track from U7's pins.
- J8.9's via moved off the mask edge. `board_checks.py` now warns of any via within 0.06 mm of a placed pad.
- **C35** is a spare 0603 bypass place on the bottom under the card's supply track, about 3 mm from J1.4. It is not
  fitted (out of the BOM and placement, no paste). If the J1.4 scope check (section 2) shows deep, fast dips during
  card writes, hand-solder a 100 nF 0603 there. The spare is **C36**, fitted on the breakout and connected to
  nothing (C14663): lift it off and move it.

### Measurements on the bare FM-1

Done on 2026-12-27 with only the FM-1, calipers, a multimeter and some resistors. They settled two questions before
ordering: J12-7's supply, and the fit of the neck and head. Results are below and in
[`docs/fm1-board/j12/MEASUREMENTS.md`](docs/fm1-board/j12/MEASUREMENTS.md). Section 2 repeats the power test with the
board fitted. A few items are still open.

#### J12-7 load test

The board may draw about 160 mA from J12-7 (FMX 25-50 mA, the card 30-100 mA, more while writing). The AC7911's
internal LDO is probably good for about 100 mA of outside load (`DESIGN.md`, "Power"). A resistor stood in for the
load, so no m-card was needed. For a repeat: use a 10-pin 0.5 mm FFC breakout if you can, because probing the J12
socket legs risks shorting pin 7 to the unprobed pins 6 and 8. Ground is pin 1 or 10.

Result (2026-12-27): **J12-7 can supply FMX, so JP1 stays bridged and no LDO is needed.**

- Full battery, readings at U2-16 / U2-8 (U2 is a 74HC595, the m-card's own power tap, see
  `docs/fm1-board/j12/j12-wiring-points.png`). Continuity from U2-16 to J12-7 and from U2's ground to J12's ground was
  about 0.05 ohm, so the readings stand for J12-7.

  | Load | Current | J12-7 |
  |---|---|---|
  | none, idle | 0 | 3.397 V |
  | none, playing | 0 | 3.397 V |
  | 38 ohm | about 89 mA | 3.396 V |
  | 28.5 ohm (38 \|\| 110) | about 119 mA | 3.396 V |

  The rail is stiff (about 0.01 ohm), with no screen or audio glitches and 0.23 V of headroom over the 3.16 V needed.
  An earlier 3.34 V at 38 ohm was a bad contact. 15 ohm (about 226 mA) was not tried.
- Low battery (a full discharge playing at max volume, about 11 hours): the FM-1 shut off with the rail at **2.881 V**.
  Switching it off and on brought it back. A 28.5 ohm load applied then took the rail to **2.5 V** and the FM-1 shut
  off again. The regulator is in dropout at the end, so the rail follows the battery with a source impedance of about
  3.8 ohm.

  So the rail falls below the RP2354's 3.135 V (VREG_AVDD minimum, not a cutoff) before the FM-1 stops. The window
  wasn't recorded. From a typical LiPo curve it's the last 5-10% of charge, roughly 30-60 minutes (an estimate).
  Accepted: the board reverts to an m-card on its own (SEL pull-downs R33 / R35 and the watchdog), so the FM-1 keeps
  its screen and card. Only FMX's extras are at risk, and the PSRAM, card and mic are below their 2.7 V minimum near the
  end. Don't repeat the heavy load near empty, as it is hard on the cell. A later improvement: FM-1 firmware watches
  its battery and hands FMX back before the sag.

Still to do:

- [ ] The FM-1's total battery current while playing, with and without the resistor. The only figure so far is about
      200 mA while playing.

#### J12 pins 6, 8 and 9

- [ ] Toggle PA2 from firmware and watch each pin with a meter or scope (`docs/FINDINGS.md`, section 5, question 1).
      Also scope J12-2 to -5 at the FM-1's real clocks (card path about 12 MHz, LCD 30-60 MHz).

#### Neck and head fit

`NECK_W` and the head outline were first estimated from a photo. The annotated photo
[`docs/fm1-board/j12/measure-neck-and-head.png`](docs/fm1-board/j12/measure-neck-and-head.png) shows where each value
was taken (N1 to N4, H1 to H3), with calipers on the board from its left and bottom edges (the PCB's own edge, not
the case). The FMX outline has the neck's right edge at 102.8 mm across (up to 72 mm) and the head from 82.4 to 96.8 mm
across and 51.5 to 76.7 mm up (`layout_pcb.py`).

Results (2026-12-27):

| Point | What | Value |
|---|---|---|
| N1 | Left edge to the left side of C52 / R25 (just right of the speaker plug, under the R97 label) | 96.2 mm |
| N1b | Left edge to the right side of C52 / R25 | 101.35 mm |
| N2 | Left edge to the right side of the 10 V electrolytic cap | 83.69 mm as found, 82.36 mm after bending the cap over |
| N3 | Bottom edge to the cap's top end | 70.44 mm |
| N4 | Left edge to the left side of the USB-C socket | 103.92 mm |
| H1 | Height of the cap above the PCB | 5.3 mm |
| H2 | Height of the speaker plug | 4.28 mm |
| H3 | Height of C52 / R25 | 0.64 mm |

- C52 / R25 sit under the new strip (96.76 to 102.76 mm).
- N2: the head's corner (82.4 mm) was over the cap at 83.69 mm. Optimist's head has the same outline and fits, so the
  cap was bent over. It now clears the corner by 0.04 mm, with no margin. Decided: it fits, no notch. Check with the
  tray print.
- N4: the neck's edge is at 102.76 mm, 1.16 mm clear.
- H1 and H2 are beside the board, not under it.

Open:

- [x] **H3:** decided to keep it as is. The strip passes over C52 / R25 with 0.16 mm to spare at the 0.8 mm hover.
      Cover the underside's exposed copper there with Kapton, and leave no tray floor (or a pocket) under the strip.
      `NECK_W` and the outline stay unchanged, so `layout_pcb.py` needs no edit.
- [ ] Boot timing: how long the FM-1 takes from power-on to its first SD access (the RP2354 needs 2-8 ms to answer).

## 2. Check it against the real thing

- [ ] **Power events.** `sim/power_events.sh` has the simulated numbers, based on an assumed FM-1 source impedance.
  - Scope C12 while the card writes on the FM-1's power alone. Simulated: 3.131 V at 100 mA, which is 4 mV **under**
    the 3.135 V minimum once VREG_AVDD's own 216 uA is counted (issue #6). If it reads under 3.135 V, a 0 ohm 0603 in
    FB1's place (same pads) gains about 7 mV (FB1's DCR).
  - Pull the USB tab while the FM-1 runs: does the RP2354 reset or carry on (`DESIGN.md`, "A dip doesn't reset the
    RP2354 (probably)")? Scope C3, C12, J4 VBUS and Q4_G for a second after the unplug, and at boot with the tab
    attached and no host.
  - Two more cases from issue #6: a **warm** unplug (board warm, tab in, FM-1 running; D5's leakage rises with heat,
    which is why R18 / R19 went to 1k / 10k), and a host that **powers down slowly** with the cable still in.
  - Each time the rail should come back to the FM-1's (about 3.2 V at C3).
- [ ] **A card inserted while running** (issue #3). The card's supply comes through R72 (2.2 ohm) with C30 as its
      reservoir. Simulated, a 4.7 uF card dips the RP2354's rail by about 0.2 V (it was 0.9 V), but real cards differ.
      - On the FM-1's power alone (USB tab off), card unmounted, scope C3 (the rail) and C12 (VREG_AVDD, the least
        headroom). Trigger on a falling edge, and insert several cards at full and low battery.
      - Record the minimum and its duration. Watch for resets, display or audio glitches and PSRAM errors. Check each
        card still initialises.
      - If the dip is too deep, next steps are more reservoir on SD_VDD (22 uF 0603, C59461) or a larger R72 (3.3 ohm
        leaves the card about 2.8 V while writing).
- [ ] **Scope J1.4** as well as C3 and C12 while the card writes (issue #4). R72 leaves 2.96 V at 100 mA and 2.74 V at
      200 mA before trace drops, and C30 is about 15 mm of track from J1.4. Measure before changing R72.
- [ ] **USB-A tongue.** Print the top copper at 1:1 (or run `hardware/tools/fab.sh` with `FORCE=1` and use the Gerber
      viewer) and hold it against a real USB-A socket. The four pads should line up with the socket's contacts.
- [ ] **The two FFC cables** (tab J5 to J6, breakout J8 to J7). Buy straight 10-way 0.5 mm cables with same-side
      contacts (type A). Before plugging one in, check with a meter that J6 pin 2 (3V3) beeps to J5 pin 9, and J6 pin 9
      (SWDIO) to J5 pin 2.
- [ ] **The mic's sound channel.** The mic hears through a 0.5 mm hole in the board, and the tray carries the sound on
      to a hole in the case's bottom wall (`DESIGN.md`, "The mic"). Not needed before ordering.
      - Print `hardware/tray/sd-mic-tray.stl` at 0.1 mm layers
        (`openscad -o hardware/tray/sd-mic-tray.stl hardware/tray/sd-mic-tray.scad`), check the tunnel is open (blow
        through it), and drill the wall where it comes out.
      - The board no longer slides in (J6 and the widened neck would hit the right rail). Tilt it, push its left edge
        under the left rail's lip, and press the right side down past two gentle snap clips (0.5 mm hooks on 7 mm
        beams).
      - Print a test first. Check that the clips click without forcing and hold (use PETG if PLA cracks), and that a
        pocket in the floor clears a hand-fitted C35.
      - Also check, from issue #6: the insertion path (the STL is manifold; with the left edge as a fixed pivot the
        collar clears by 0.04 mm at 7 degrees but hits at 9, so the board has to slide a little as it tilts), the
        0.30 mm gap along each beam, the hook overhang printing cleanly, and the beams not cracking (pressing on the
        hook's inner edge shortens the beam to about 5 mm, about 2.4 % strain rather than 1.2 %). With C35 fitted,
        check that it clears the FM-1's mainboard through the 0.8 mm floor.
- [ ] **Fit with a real board and the printed tray.** A 1:1 paper print fits in the case (2026-12-30). The outline is
      Optimist v7's, with the USB tab and breakout snapped off. Still to check: the tray, and the battery cable, which
      runs over the lower part of the board. Also confirm the widened neck (6 mm wider than Optimist's on the right,
      `NECK_W` in `layout_pcb.py`) clears the FM-1's parts on a real unit.

## 3. Make the files and order

- [ ] **Check stock:** `python3 hardware/tools/jlcpcb_tool/jlc_lookup.py --cost hardware/sd-mic-board/bom.csv 5`. It
      flags any part that is short for the run and any part Economic assembly can't place.
- [ ] **L1** (Abracon AOTA-B201610S3R3-101-T, C42411119). Stock comes and goes: 1,362 on 2026-12-14, 4 and then 74 on
      2026-12-15. Recheck at order time. Don't swap it for another inductor (Raspberry Pi's design guide). If it's
      short, in order:
      1. Pre-order it on its part page (minimum 31, $0.2849 each; a parts coupon may cover it). It goes into My Parts
         Lib and must arrive before the board order, so allow a week or more.
      2. Idle parts (other customers' surplus, see jlcpcb.com/help/article/instructions-for-reselling-idle-components):
         `jlc_lookup.py --code C42411119` shows any listings.
      3. Global Sourcing for L1 in the BOM step.
      4. Leave L1 off the assembly and hand-solder it (Digi-Key / Mouser), polarity dot to the silkscreen.
- [ ] **J3** (XUNPU FPC-0.5AS-10PWBH20, C3446068). Out of stock at JLCPCB on 2026-12-15 and 2026-12-17. Decided: no
      substitute. Wait for restock, or pre-order on its part page (minimum 63, about $0.14 each, into My Parts Lib; no
      extra fee, but it must arrive before the board order).
- [ ] **U8, U9** (TMUX1574RSVR, C2673120). 0 in stock on 2026-12-29 (9, then 10, then 0 over the preceding days), no
      idle listings. 5 boards need 10. Options, in order:
      1. Pre-order on its part page (minimum 6, about $1.55 each, into My Parts Lib; allow a week or more). Buy at
         least 10; 12 leaves a spare (about $19).
      2. Wait for a restock and recheck at order time (`jlc_lookup.py --code C2673120`).
      3. Don't hand-solder it (small leadless part, on every board) and don't swap it (that changes the schematic and
         layout).
- [ ] **Make the files:** `hardware/tools/fab.sh hardware/sd-mic-board`. It runs every check first, then writes the
      Gerber zip, `bom.csv` and `cpl.csv` to `hardware/sd-mic-board/fab/`. Commit them. The pre-push hook
      (`git config core.hooksPath .githooks`, once per clone) refuses a push whose fab files are stale.
- [ ] **Order settings:** 4 layers, 1.6 mm, LeadFree HASL (not OSP, which forces Standard assembly), green,
      **Economic** assembly, top side, 5 boards. If Economic is greyed out, change any setting and change it back.
- [ ] **Check each part's rotation in the assembly preview.** Pay most attention to U3 (the RP2354), J1 (card socket),
      J2 and J3 (FPC sockets) and U5 (the mic: pin 1 at the silkscreen's dot, the corner towards the bottom edge and
      J1, so its port sits over the board's hole). `fab.sh` already rotates 12 parts for JLCPCB's footprints
      (`jlc_cpl.json`, and `jlc_cpl_fix.json` by hand). Check that those landed right, above all:
      - **L1:** white polarity dot at the 1V1 end, C11's side (Raspberry Pi's regulator depends on it).
      - **D1:** cathode mark on the GND side.
      - **U6** (the SRV05-4 ESD array on the tab): `jlc_cpl.py` couldn't check its pin names, so check pin 1 against
        the silkscreen.

      D5, Q1 and Q5 were checked in the preview on 2026-12-17.
- [ ] **When the boards arrive:** put a 0.5 mm shim (plastic or Kapton) on the back of the USB tongue for a snug fit in
      a socket.
- [ ] **On the first board:**
      - USB enumeration with the 22 ohm R12 / R13 (fit 27 ohm if it's marginal).
      - Scope the PSRAM's CE# and CLK against VDD on a cold boot. CE# should be within 200 mV of VDD (R60).
      - With the FM-1 off and USB in, check J12-7 stays at 0 V (Q3, the ideal diode; `DESIGN.md`, "Power").
      - The mic: console `m`, then scope 2.82 MHz on GPIO9 (U5's CLK) and DATA toggling on GPIO11. Press `a` a few
        times while talking: the samples should move, and sit near 0 in silence.

## Optional

- [ ] Bring-up on a Pico 2 wired to an FM-1 (`firmware/addon/build.sh pico2`, pins in `firmware/addon/src/pins.h`).
      It is the cheapest real test of the firmware and doesn't need the board. Skipped on 2026-12-30 in favour of going
      straight to the board.
