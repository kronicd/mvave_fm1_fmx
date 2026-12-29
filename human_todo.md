# Before ordering the boards

Only the things that need you: hands, eyes, a real FM-1 or your JLCPCB account. In order. The longer work list is
[`todo.md`](todo.md).

## 1. Finish the board in KiCad

The board is placed (and hand-edited) and routed. How it was routed, and how not to export for Freerouting, is in
[`hardware/sd-mic-board/README.md`](hardware/sd-mic-board/README.md), "PCB".

- [x] Route it (2026-12-14: Freerouting, with RUN / GPIO16-18 under U3 redone after C16 moved to make room).
- [x] DRC with the schematic check: no errors, nothing unconnected; 12 expected warnings (narrow copper between
      Raspberry Pi's paired vias, silk, J10's footprint without paste: `hardware/sd-mic-board/README.md`).
- [x] Commit the routed board.
- [x] Look it over in KiCad: two spots on `hardware/sd-mic-board/sd-mic-board.kicad_pcb`
  - How to look
    - Coordinates are KiCad's page mm (x right, y down), read from the saved board on 2026-12-27.
    - U3 (the RP2354) is at (45.0, 86.0), L1 at (47.0, 78.8), C16 at (47.65, 91.3).
    - Find a part with `Ctrl+F`, show one layer at a time (F.Cu, In1.Cu, In2.Cu, B.Cu), and highlight a track's net (backtick) to follow it.
    - Use the Measure tool for distances.
    - Both spots pass the DRC, so this is a judgement call, not a rule check.
  - Spot 1: the tracks under U3's bottom edge, round C16
    - Result (2026-12-27): looked over in KiCad at C16: OK. The gaps measure as expected (about 0.12 to 0.15 mm), and nothing touches.
    - What's there
      - U3's bottom pins are at y 89.45: RUN (x 46.2), GPIO16 (46.6), GPIO17 (47.0), GPIO18 (47.4), and IOVDD (47.8, 3V3).
      - They are only 0.4 mm apart, so the tracks fan out sideways.
      - C16 is IOVDD's 100 nF cap, 1.9 mm below the pins at y 91.3. It is turned 180 degrees, so its GND pad is on the left (x 47.17) and its 3V3 pad on the right (x 48.13).
    - Check
      - The four tracks leave their pins cleanly and don't touch or cross each other or C16's pads.
      - The tight points: GPIO17's track passes 0.12 mm from C16's GND pad (left side, x 46.7), and GPIO16's via at (48.75, 90.95) is 0.12 mm from C16's 3V3 pad. The board's minimum clearance is 0.127 mm, so both sit right at the limit. Measure them.
      - C16's 3V3 side is fine: straight down from pin 30 (about 1.9 mm) with a via beside the pad at (48.07, 91.96).
      - C16's GND side is the weaker one: a 0.3 mm track about 2.4 mm long down to y 93.7, and the nearest GND vias, (49.03, 91.96) and (44.37, 91.96), are 1.9 to 2.8 mm away. See where it really joins ground, and whether a nearer via fits.
      - On B.Cu, RUN runs along y 91.44 under C16 (x 46.2 to 50.1). Check it clears C16's two vias at (48.07, 91.96) and (49.03, 91.96): about 0.2 mm now. A short on RUN would hang the chip.
    - Fail if
      - Any track touches a pad or via of another net.
      - C16's 3V3 or ground path turns out to be long.
  - Spot 2: USB D+ / D- next to L1 (the core regulator's inductor and switching node)
    - The rule: keep D+ / D- from running along or under L1. Crossing it is fine. Raspberry Pi's guide only says the regulator's layout is critical. It doesn't say where USB must go, so this rule is ours.
    - What's there
      - USB_DM (pin 51) and USB_DP (pin 52) are on U3's top edge (y 82.55, x 45.8 and 45.4), right beside 1V1 (pin 50) and VREG_LX (pin 48).
      - Both lines start beside the regulator and have to leave past L1 at (47.0, 78.8). Its pads are at x 46.3 (1V1) and 47.7 (VREG_LX).
      - C10 and C11 are just below L1, and C12 and R15 to its right.
      - VREG_LX has a copper pour at x 47 to 48, y 78 to 83 on F.Cu.
    - What the saved board shows (check it on screen)
      - D+ (net `Net-(U3-USB_DP)`, F.Cu)
        - Climbs L1's left side at x 45.66, from y 79.1 to 77.9: about 0.25 mm from the inductor's left edge.
        - Then runs right along L1's top at y 77.15, to x 47.63: about 0.85 mm above the body and the VREG_LX pour.
      - D- (net `Net-(U3-USB_DM)`)
        - Drops to B.Cu at about (44.84, 80.1).
        - Runs diagonally, then along y 78.34 from x 46.6 to 48.85: directly under L1's body for about 2.2 mm. The In1.Cu ground plane and In2.Cu 3V3 plane are between it and L1.
        - Returns to F.Cu at (49.64, 77.75).
      - Both then go on to R12 / R13 and the USB tab's pads.
    - So by that reading
      - D+ runs along L1 and D- runs under it, which is what the rule says shouldn't happen.
    - Check
      - How close each line runs to L1's body and the VREG_LX pour, and for how many mm.
      - Whether In1.Cu (GND) and In2.Cu (3V3) are solid under L1.
      - Whether a route that keeps well clear exists. Both pads start about 1.6 mm from the LX pin, so some closeness can't be avoided.
    - Result (2026-12-29)
      - Looked at in KiCad: D- was under L1's body on B.Cu, so it was re-routed by hand.
      - D- now climbs L1's left side on B.Cu (x 45.7, about 0.22 mm from the body) and runs along its top (y 77.46, about 0.47 mm above it). D+ still runs on F.Cu along the left side and the top (y 77.15).
      - So nothing runs under L1 any more, but both lines still run along it at 0.2 to 0.5 mm, as a pair. Accepted: USB is only for programming, and the first board's enumeration test is the check.
      - Zones refilled and saved; DRC 0 errors, 0 unconnected, the same 13 warnings; `fab.sh` passes (fab files regenerated).
    - If it's too close
      - Re-route D+ and D- away from L1. That is a layout change: then `fab.sh` and a fresh DRC.
      - Or accept it. USB is only for programming, the console and UF2, and nothing in normal use needs it. A full-speed line is fairly tolerant, and the first board's USB enumeration test (section 3, last item) will show a problem. If it doesn't enumerate, look here first.
- [x] **Fix the Q3 / Q4 ideal diode** (review and issue #2, 2026-12-15): it latched on and fed a switched-off FM-1
      through J12-7. Fixed with the USB tab's Q5 and R71 (DESIGN.md, "The Q3 / Q4 latch, and its fix");
      `sim/fm1_diode.sh` checks it. Plugging the tab in or out while the FM-1 runs dips the rail; it probably does not reset the RP2354 (DESIGN.md, sim/power_events.sh).
- [x] **Finish the routing in KiCad** (2026-12-16): the latch line, USB D- (the board side short beside D+; on the
      tongue from the finger's back), SD_VDD, and the last two vias off their pads. DRC: no errors, nothing
      unconnected, no parity issues, the 11 usual warnings; no vias in populated pads; USB D+ / D- within 1.7 mm of
      each other on all three sections; the RP corner's 114 locked items untouched. Fab files regenerated.
- [x] **USB unplug with the FM-1 on** (issue #4): D5 (Schottky, J4's VBUS to U7's input, net TAB_VBUS_IN with C50 and U7.3),
      R73 (U7's output to GND; 2.2k since 2026-12-17) and U6 pin 5 open, routed 2026-12-17. Simulated (`sim/usb_unplug.sh`,
      `sim/usb_boot_nohost.sh`, `sim/power_events.sh`); the bench check is in section 2.
- [x] **Reroute the widened supply runs** (issue #4, done 2026-12-17): `3V3_FB`, `SD_VDD` and `TAB_VBUS_IN` are now in the board's Power netclass
      (0.3 mm), and the narrow (0.15 mm) tracks on `3V3_FB`, `TAB_VBUS_IN`, `TAB_3V3_USB` and `TAB_GND` are deleted (the vias are
      kept as anchors): 24 ratsnest lines. `SD_VDD` was widened by hand to 0.28 mm with a 0.15 mm neck at J1's pads and kept.
      Then DRC and `hardware/tools/fab.sh`.
- [x] **R73 is 2.2k** (2026-12-17, `sim/power_events.sh`): USB pulled with the FM-1 running dips the rail for ~5 ms, was ~180 ms at 100k.
- [x] **Inner planes on the snap-off boards** (2026-12-17): TAB_GND on the tab's In1 and In2, BRK_GND / BRK_3V3 on the
      breakout's, clear of the bridges; the tab's ground pads on vias to them.
- [x] **J8.9's via** moved off the mask edge (2026-12-17; `board_checks.py` warns of any via within 0.06 mm of a placed pad).
- [x] **XOUT shortened** (2026-12-17): U3 pin 22 to R11 is 11.0 mm with 2 vias (was 25.6 mm); XTAL_OUT (Y1.3, C25, R11)
      6.3 mm, C25's GND on its own via. SD_VDD is 0.3 mm all the way into J1.4.
- [x] **C50 / C51 nearer U7** (2026-12-17): 2.5 mm and 1.6 mm of track from U7's pins (were 11.4 and 8.8 mm).
- [x] **A spare bypass place at J1.4** (issue #4): C35, an 0603 on the bottom under the card's supply track, ~3 mm from
      J1.4, **not fitted** (out of the BOM and the placement, no paste). If the J1.4 scope check (section 2) shows deep
      fast dips during card writes, solder a 100 nF 0603 there by hand: the spare is **C36**, fitted on the expansion
      breakout and connected to nothing (C14663); lift it off and move it.

## Measurements on the bare FM-1 (no FMX board needed)

Do these first: they need only the FM-1, calipers, a multimeter and some resistors, and they settle two open
questions before ordering (J12-7's supply, and the neck and head's fit). The annotated photo
[`docs/fm1-board/j12/measure-neck-and-head.png`](docs/fm1-board/j12/measure-neck-and-head.png) shows where to take the
mechanical measurements (N1 to N4, H1 to H3). Record each value here or in
[`docs/fm1-board/j12/MEASUREMENTS.md`](docs/fm1-board/j12/MEASUREMENTS.md). Later, section 2 repeats the power test with the board fitted.

### J12-7 load test (no m-card: a resistor stands in for the load)

The board may draw about 160 mA from J12-7 (FMX 25-50 mA, the card 30-100 mA, more while writing). The AC7911's
internal LDO is probably good for about 100 mA of outside load (`DESIGN.md`, "Power"). Use a 10-pin 0.5 mm FFC breakout
if you can: probing the J12 socket legs risks shorting pin 7 to the unprobed pins 6 and 8. Ground is pin 1 or 10.

- [ ] Fully charged battery, stock firmware, screen on. Measure J12-7 to ground with no load, steady and while sound
      plays (docs say 3.2 V by M-VAVE's code, 3.5 V by a probe).
- [ ] Put a resistor between J12-7 and ground for a few seconds at a time, smallest load first: 100 Ω (about 32 mA,
      1/4 W), 47 Ω (68 mA, 1/2 W), 33 Ω (97 mA, 1 W), 22 Ω (145 mA, 1 W). For each: the voltage at J12-7, and any screen,
      audio or key glitch or reset. Stop and remove the load if J12-7 falls below about 3.0 V. A scope on J12-7 shows dips
      and ripple the meter misses.
- [ ] Pass: J12-7 stays above about 3.16 V at the load the board will draw (the board's rail is about 0.02 V lower after
      FB1 and Q3; the RP2354 needs 3.135 V). If it sags more than that at 47 Ω, cut JP1 and feed TP4 from an LDO off
      the battery.
- [x] Results (2026-12-27, full battery, resistors only): idle
      3.397 V, playing 3.397 V, 38 ohm (about 89 mA) 3.396 V, 38 || 110 = 28.5 ohm (about 119 mA) 3.396 V: a 1 mV drop,
      so the rail is stiff (about 0.01 ohm), no screen or audio glitches. An earlier 3.34 V at 38 ohm was a bad
      contact. That is a pass with about 0.23 V of headroom over 3.16 V. The 15 ohm (about 226 mA) was not tried.
      U2 is a 74HC595 (pin 16 VCC, pin 8 GND: the m-card's own power tap, `docs/fm1-board/j12/j12-wiring-points.png`); its
      the readings were taken at U2-16 / U2-8, and both continuities measured about 0.05 ohm (U2-16 to J12-7, and the
      ground to J12's ground), so they stand for J12-7.
- [x] Low battery (2026-12-27, a full discharge playing at max volume, the rail read at U2-16): about 11 hours from a full
      charge to the FM-1 shutting off, with the rail at **2.881 V**. Switching the FM-1 off and on brought it back. A
      28.5 ohm load applied then took the rail to **2.5 V** and the FM-1 flicked off again: the regulator is in dropout at
      the end, so the rail follows the battery and its source impedance is about 3.8 ohm (it was about 0.01 ohm when full).
      The rail therefore falls below the RP2354's 3.135 V (VREG_AVDD, a datasheet minimum, not a cutoff) before the FM-1
      stops. The window wasn't recorded; from a typical LiPo curve it's the last 5-10% of the charge, roughly 30-60
      minutes (an estimate). Accepted: the board returns to an m-card on its own (the SEL pull-downs R33 / R35 and the
      watchdog), so the FM-1 keeps its screen and card; only FMX's extras are at risk, and the PSRAM, the card and the
      mic are below their minimum (2.7 V) near the end. Don't repeat the heavy load near empty (hard on the cell). A later
      improvement, not for now: FM-1 firmware watches its battery and hands FMX back before the sag.
      **Result: J12-7 can supply FMX (stiff to 119 mA at 3.397 V when charged), so JP1 stays bridged and no LDO.**
- [ ] The FM-1's total battery current while playing, with and without the resistor (the only figure so far is about
      200 mA while playing).

### J12 pins 6, 8 and 9

- [ ] Toggle PA2 from firmware and watch each pin with a meter or scope (`docs/FINDINGS.md`, section 5, question 1). Also
      scope J12-2 to -5 at the FM-1's real clocks (card path about 12 MHz, LCD 30-60 MHz).

### Neck and head fit

`NECK_W` and the head outline are estimated from a photo. The annotated photo
[`docs/fm1-board/j12/measure-neck-and-head.png`](docs/fm1-board/j12/measure-neck-and-head.png) shows where to measure, by
eye only: take every value with calipers on the board, from its left and bottom edges (the PCB's own edge, not the
case). The FMX outline: the neck's right edge at 102.8 mm across (up to 72 mm), the head from 82.4 to 96.8 mm across and
51.5 to 76.7 mm up (`layout_pcb.py`).

- [x] **N1**: left edge to the left side of the small parts C52 / R25 (just right of the speaker plug, under the R97
      label): **96.2 mm**. They sit under the new strip (96.76 to 102.76 mm); see H3.
- [x] **N1b**: left edge to the right side of the same parts: **101.35 mm**.
- [x] **N2**: left edge to the right side of the 10 V electrolytic cap: **83.69 mm** as found, which put the head's
      corner (82.4 mm) over the cap. Optimist's head is the same outline and fits, so the cap was bent over to
      **82.36 mm**: 0.04 mm clear, no margin. Decided: it fits, no notch. Check with the tray print.
- [x] **N3**: bottom edge to the cap's top end: **70.44 mm**.
- [x] **N4**: left edge to the left side of the USB-C socket: **103.92 mm**; the neck's edge is at 102.76 mm, 1.16 mm clear.
- [x] **H1, H2, H3**: height above the PCB of the cap, the speaker plug and C52 / R25: **H1 5.3 mm, H2 4.28 mm, H3 0.64 mm**.
      H1 and H2 are beside the board, not under it. **H3 is open**: the strip passes over C52 / R25 with 0.16 mm to spare
      at the 0.8 mm hover. Decide: keep it (Kapton over the underside's exposed copper there, and no tray floor, or a
      pocket, under the strip), or narrow `NECK_W`.
- [ ] Then change `NECK_W` / `NECK_TOP` / the head in `layout_pcb.py` if needed and re-run `fab.sh`.
- [ ] Boot timing: how long the FM-1 takes from power-on to its first SD access (the RP2354 needs 2-8 ms to answer).

## 2. Check it against the real thing

- [ ] **Power events** (`sim/power_events.sh` has the simulated numbers; these two are what it had to assume): scope C12
      while the card writes on the FM-1's power alone (simulated: 3.131 V at 100 mA, 4 mV **under** 3.135 V once
      VREG_AVDD's own 216 uA is counted, issue #6; all on an assumed FM-1 source impedance). If it reads under 3.135 V,
      a 0 ohm 0603 in FB1's place gains ~7 mV (FB1's DCR; same pads), and pull the USB tab while the FM-1 runs: does the RP2354 reset, or carry on (DESIGN.md,
      "A dip doesn't reset the RP2354 (probably)")? Scope C3, C12, J4 VBUS and Q4_G for a second after the unplug, and at
      boot with the tab attached and no host. Issue #6's two more: a **warm** unplug (the board warm, the tab on, the
      FM-1 running; D5's leakage rises with heat, the reason R18 / R19 went to 1k / 10k), and a host that **powers
      down slowly** with the cable still in. Each time, the rail should come back on the FM-1 (3.2 V or so at C3).
- [ ] **A card put in while it runs** (issue #3): the card's own supply now comes through R72 (2.2 ohm) with C30 as
      its reservoir; simulated, a 4.7 uF card dips the RP2354's rail ~0.2 V (it was ~0.9 V), but real cards differ.
      On the FM-1's power alone (USB tab off), card unmounted: scope C3 (the rail) and C12 (VREG_AVDD, the one with
      the least headroom: 3.135 V minimum), trigger on a falling edge, and insert several cards, at a full and a low
      battery. Record the minimum and how long it lasts, and watch for resets, display or audio glitches and PSRAM
      errors; check each card still initialises. If it's still too deep, more reservoir on SD_VDD (22 uF 0603,
      C59461) or a larger R72 (3.3 ohm leaves the card ~2.8 V writing) are the next steps.
- [ ] **Scope J1.4** as well as C3 and C12 when the card writes (issue #4): 2.2 ohm leaves 2.96 V at 100 mA and 2.74 V at
      200 mA before trace drops; C30 is ~15 mm of track from J1.4. Measure before changing R72.
- [ ] **USB-A tongue:** print the top copper at 1:1 (or `hardware/tools/fab.sh` with `FORCE=1` and the Gerber viewer)
      and hold it against a real USB-A socket: the four pads should line up with the socket's contacts.
- [ ] **Fit in the FM-1:** the outline is Optimist v7's (the USB tab and the expansion breakout snap off before it
      goes in); check the board in the case and the tray.
- [ ] **The widened neck and head:** 6 mm wider than Optimist's on the right (`NECK_W` in `layout_pcb.py`), from
      the body's top up to the head, estimated from a photo of an installed Optimist board. Measure on a real FM-1,
      and check the board's underside clears the FM-1's parts there.
- [ ] **Power from J12-7:** measure what the FM-1's 3.3 V on J12 pin 7 can supply. The board may draw up to about
      160 mA with the card writing (`hardware/sd-mic-board/DESIGN.md`, "Power", which has the procedure: scope
      J12-7 while an m-card writes, then again with about 60–80 mA of extra load). If it can't, cut JP1 and feed
      TP4 from an LDO off the battery.
- [ ] **The two FFC cables** (tab J5 to J6, breakout J8 to J7): buy straight 10-way 0.5 mm cables with same-side
      contacts (type A). Before plugging one in, check with a meter that J6 pin 2 (3V3) beeps to J5 pin 9 and J6
      pin 9 (SWDIO) to J5 pin 2.
- [ ] **The mic's sound channel:** the mic hears through a 0.5 mm hole in the board; the tray carries it on to a hole
      in the case's bottom wall (`hardware/sd-mic-board/DESIGN.md`, "The mic"). Print `hardware/tray/sd-mic-tray.stl`
      (`openscad -o hardware/tray/sd-mic-tray.stl hardware/tray/sd-mic-tray.scad`) at 0.1 mm layers, check the
      tunnel is open (blow through it), and drill the wall where it comes out. Not needed before ordering. The board
      no longer slides in (2026-12-17: J6 and the widened neck would hit the right rail): tilt it, push its left edge
      under the left rail's lip, and press the right side down past two gentle snap clips (0.5 mm hooks on 7 mm beams).
      Print a test first and check the clips click without forcing, and hold; PETG if PLA cracks. A pocket in the floor
      clears a hand-fitted C35. Issue #6's checks for the trial print: the insertion path (the STL is manifold since issue #6's fix:
      0 non-manifold edges) (with the left edge as a
      fixed pivot the collar clears by +0.04 mm at 7 degrees but hits at 9: the board has to slide a little as it
      tilts), the 0.30 mm gap along each beam, the hook overhang printing cleanly, the beams not cracking (pressing on
      the hook's inner edge shortens the beam to ~5 mm: ~2.4 % strain, not 1.2 %), and, with C35 fitted, that it
      clears the FM-1's mainboard through the 0.8 mm floor.

## 3. Make the files and order

- [ ] Check stock: `python3 hardware/tools/jlcpcb_tool/jlc_lookup.py --cost hardware/sd-mic-board/bom.csv 5`. It flags any part
      short for the run, and any part Economic assembly can't place.
- [ ] **L1** (Abracon AOTA-B201610S3R3-101-T, C42411119): **74** at JLCPCB on 2026-12-15 (4 earlier that day,
      1,362 on 2026-12-14, 0 on 2026-12-13): it comes and goes. Recheck at order time. If it's short, in order:
      1. **Pre-order** it on its part page (minimum 31, $0.2849 each; a parts coupon may cover it). It goes into My
         Parts Lib and must arrive before the board order; allow a week or more.
      2. **Idle parts** (other customers' surplus, jlcpcb.com/help/article/instructions-for-reselling-idle-components):
         `jlc_lookup.py --code C42411119` shows any listings (none on 2026-12-13).
      3. Global Sourcing for L1 in the BOM step.
      4. Leave L1 off the assembly and hand-solder it (Digi-Key / Mouser), polarity dot to the silkscreen.
      Don't swap it for another inductor (Raspberry Pi's design guide).
- [ ] **J3** (XUNPU FPC-0.5AS-10PWBH20, C3446068): **out of stock** at JLCPCB on 2026-12-15 and again at issue #6's
      review (2026-12-17; L1 had 3 then). Decided (2026-12-17): no substitute, J3 stays. Wait
      for it to come back, or pre-order it on its part page (minimum 63, about $0.14 each, into My Parts Lib; no
      extra fee, but it must arrive before the board order). L1 the same way (above).
- [ ] **U8, U9** (TMUX1574RSVR, C2673120): **0 in stock** at JLCPCB on 2026-12-29 (9 on 2026-12-27, then 10, then 0:
      it comes and goes). 5 boards need 10. Idle parts: none listed. Options, in order:
  1. Pre-order it on its part page (minimum 6, about $1.55 each, into My Parts Lib; it must arrive before the board
     order, allow a week or more). Buy at least 10 for 5 boards; 12 leaves a spare (about $19).
  2. Wait for a restock, and recheck at order time (`jlc_lookup.py --code C2673120`).
  3. Don't hand-solder it (a small leadless part, on every board) and don't swap it (that changes the schematic and layout).
- [ ] Make the files: `hardware/tools/fab.sh hardware/sd-mic-board` (Gerber zip, `bom.csv`, `cpl.csv` in
      `hardware/sd-mic-board/fab/`; it runs every check first). Commit them: the pre-push hook (`git config
      core.hooksPath .githooks` once per clone) refuses a push whose fab files are stale.
- [ ] Order settings: **4 layers, 1.6 mm, LeadFree HASL** (not OSP: it forces Standard assembly), green,
      **Economic** assembly, top side, 5 boards. If Economic is greyed out, change any setting and back.
- [ ] In the assembly preview, check each part's rotation, especially U3 (the RP2354), J1 (the card socket), J2 and
      J3 (the FPC sockets) and U5 (the mic: its pin 1 at the silkscreen's dot, the corner towards the bottom edge
      and J1, so its port sits over the board's hole). `fab.sh` already turns 12 parts for JLCPCB's footprints
      (`jlc_cpl.json`, and `jlc_cpl_fix.json` by hand): check those landed right, above all **L1: its white
      polarity dot at the 1V1 end, C11's side** (Raspberry Pi's regulator depends on it), **D1: its cathode
      mark on the GND side**, and **U6** (the SRV05-4 ESD array on the tab): `jlc_cpl.py` couldn't check its pin
      names, so check its pin 1 against the silkscreen. (D5, Q1 and Q5 checked in the preview on 2026-12-17.)
- [ ] When the boards come: a 0.5 mm shim (plastic or Kapton) on the back of the USB tongue, for a snug fit in a
      socket.
- [ ] On the first board: USB enumeration with the 22 Ω R12 / R13 (fit 27 Ω if it's marginal); scope the PSRAM's
      CE# and CLK against VDD on a cold boot (CE# within 200 mV of VDD, R60); with the FM-1 off and USB in, check
      J12-7 stays at 0 V (Q3, the ideal diode, DESIGN.md "Power"); the mic: console `m`, then scope 2.82 MHz on
      GPIO9 (U5's CLK) and DATA toggling on GPIO11, and `a` a few times while talking (the samples move; silence near 0).

## Optional, any time

- [ ] Bring-up on a Pico 2 wired to an FM-1 (`firmware/addon/build.sh pico2`; the pins are in
      `firmware/addon/src/pins.h`): the cheapest real test of the firmware, and it doesn't need the board.
