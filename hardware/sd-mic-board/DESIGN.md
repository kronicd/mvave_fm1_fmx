# FMX addon: design

The board sits between the M-VAVE FM-1's mainboard and its LCD, on the LCD's connector J12. This is the "switching
design" on `main`. The earlier design, where the RP2354 pretended to be the SD card, is on the `pre-switching` branch.

**Status:** the schematic is done and ERC-clean. The PCB is placed, hand-edited and routed, with the fixes from issues
#1-#5. DRC on the saved board shows no errors and nothing unconnected, and `fab.sh`'s checks pass. The first 5 boards
were ordered from JLCPCB on 2027-01-01 and have not arrived or been tested. Every value here is a first pass.

## Overview

The board gives the FM-1 a microSD card (as m-card does), an RP2354A with 8 MB of PSRAM, a microphone, and a way for
the RP2354 to take over the LCD and send audio back.

Two bus switches decide who talks to the card and to the LCD. At power-up both belong to the FM-1, so the board is a
plain m-card and existing firmware works as before. The RP2354 listens on the FM-1's bus all the time. FM-1 firmware
that knows about the addon sends a "knock" (a sequence no other firmware sends). After that it can read the mic and
ask for the LCD or the card to be handed over.

```
 FM-1 J12 ──J2──┬──────────────────────────── RP2354 GPIO19–22 (through R6, R4, R5, R3: always listening)
                │
                ├── CLK, MOSI, J12-2 (via R32), NOT LCD_CS (U10) ──A┐
                │                                                   ├─ U9 (TMUX1574) ── microSD, SPI mode
                │                         RP2354 SPI1 (GPIO24–27) ─B┘
                │
                ├── LCD_CS, D/C, CLK, MOSI ─────────────────────────A┐
                │                                                   ├─ U8 (TMUX1574) ── J3 ── the LCD (ST7789V)
                │                         RP2354 SPI0 (GPIO2–5) ───B┘
                └── J12 pins 1, 6–10: straight through to J3
```

| Mode | Card (U9) | LCD (U8) | When |
|---|---|---|---|
| m-card (power-up default) | FM-1 | FM-1 | Always, unless FM-1 firmware asks for more. The RP2354 only listens |
| Display mode | FM-1 | RP2354 | FM-1 firmware hands over the LCD. The RP2354 passes the FM-1's drawing on and draws too |
| RP2354 has the card | RP2354 | either | FM-1 firmware hands the card over (unmounted), or the board is out of the FM-1 |

The mic works in every mode, including m-card mode: the FM-1 reads it on the LCD's select.

**Why switches.** In the earlier design the RP2354 emulated an SD card and passed every block through to the real one.
Every firmware then depended on the emulation keeping up with the FM-1's SPI, and a blank or crashed RP2354 meant no
card at all. With switches, the card is wired to the FM-1 the way m-card does it, and the RP2354 is in the path only
when new firmware asks.

## The FM-1 side

J2 takes the cable from J12, and J3 is the LCD's own cable. Both sockets are turned on the board, so a socket's pin n
is J12's pin 11 − n (`netlist.py` wires them by place).

J12's pinout (from Optimist's probing):

| Pin | Signal |
|---|---|
| 1, 10 | GND |
| 2 | PC8: the LCD's D/C, and the card's data out |
| 3 | PC7: LCD_CS |
| 4 | PC9: SPI clock |
| 5 | PC10: SPI MOSI |
| 6, 8, 9 | Unknown. Passed straight through, with test pads TP1–TP3 |
| 7 | 3.3 V |

| Part | Job |
|---|---|
| R1 4.7k | LCD_CS pull-down, so the LCD is selected (and the card not) while the FM-1 resets. 4.7k rather than 47k because of RP2350 erratum E9 (below). It costs the FM-1's pin 0.7 mA while LCD_CS is high |
| R6 470 Ω | LCD_CS to GPIO19. GPIO19 watches the FM-1's select. It can also drive audio back on PC7 (S/PDIF) without a fight if the FM-1 drives it too (7 mA at most). m-accelerator uses 510 Ω |
| R4, R5 330 Ω | The FM-1's clock and MOSI into GPIO20 and GPIO21 (Optimist v7's values) |
| R3 150 Ω + R2 47k | GPIO22's replies onto J12-2. R3 is m-card v1.1's 150 Ω, which reads at 12 MHz on an FM-1, and limits the current if both sides ever drive the line. R2 holds the line high |
| R32 150 Ω | The card's data out onto J12-2, through U9 (m-card's value) |
| U10 74LVC1G04 | Makes the card's CS = NOT LCD_CS, so the card is selected while the LCD isn't, as on m-card. A gate rather than a transistor and pull-up, because the card must let go of the bus the moment the FM-1 selects the LCD, and a pull-up takes hundreds of ns |
| R34 100k | Holds the LCD's CS high (deselected) while U8 switches. In the default mode it meets R1's 4.7k pull-down through U8. With 10k, LCD_CS sat at 1.06 V (undefined for the inverter and the panel) whenever the FM-1's pin floated. 100k gives 0.15 V |

### How the FM-1 reaches the RP2354

The protocol (knock, ops, replies) is defined in `firmware/common/fmx_proto.h`. FMX stands for "FM-1 eXpansion".

- **Listening.** While LCD_CS is low, the FM-1 is talking to the LCD, and the RP2354 hears it too.
- **The knock** is an ST7789 NOP followed by the data "FMX2".
- **The ops** are commands F0h–F9h and FBh. No ST7789V command uses those (its last commands are ECh, FAh, FCh and FEh,
  from section 9.2 of the datasheet in `docs/parts/`), so the panel ignores them. FAh, FCh and FEh stay the panel's, and
  display mode still passes them on.
- **Clock speed.** The RP2354's receiver polls instead of waiting, so it follows an SPI clock of up to 10 MHz (15 PIO
  cycles a bit at 150 MHz; below 11 cycles a bit it breaks). The FM-1 must send the knock and every op at 10 MHz or less, not at
  the panel's 60 MHz. At 60 MHz the RP2354 only sees garbage, which is harmless.
- **Replies** come back on J12-2 during a read selection, also clocked at 10 MHz or less. The RP2354 lets the first
  byte go by (the FM-1 drives D/C for it), then drives J12-2.
- **No bus fights.** A second PIO state machine floats J12-2 within two PIO cycles of every LCD_CS rise, in hardware,
  so the RP2354 and the card never drive it at once. With LCD_CS high, the card answers on J12-2 instead, as on
  m-card.

**The knock is a lease.** It lasts 1 s after the last valid op. FM-1 firmware sends an op (a mic read, or the no-op
keepalive F8h) at least every 250 ms. If none comes (the FM-1 reset or crashed), the RP2354 gives the panel and the
card back, stops the mic and forgets the knock, so the FM-1 is an m-card again within a second.

The switches change only between transfers (LCD_CS high). An op or a lease expiry only says which side they should be
on, and the change happens at the next gap. A reply nobody reads within 3 ms is dropped.

**Keeping m-card firmware working.** A blank, resetting or bootloader-mode RP2354 has all its pins as inputs, and the
switches' selects are pulled to the FM-1's side, so the board behaves as an m-card. Only buggy RP2354 firmware could
disturb the FM-1's bus, and the series resistors limit the current then.

The firmware also runs a 500 ms watchdog. If its main loop stops, the chip resets, the selects fall back to their
pull-downs and the board is an m-card again.

The firmware takes GPIO19–22 into PIO with their internal pulls off. GPIO22's reset pull-down would otherwise pull
J12-2 down against R2, and a blank chip still has it on. On the first board, measure J12-2's idle level blank and
running, and consider R2 at 4.7–10k if it's low.

## The switches (U8, U9)

TI TMUX1574RSVR (C2673120, UQFN-16 1.8 × 2.6 mm): a 4-channel 2:1 CMOS switch. 2 Ω typical, 7.5 pF, signals 0–5.5 V at
any supply, powered-off protection, 1.2 V logic threshold. Datasheet: `docs/parts/TMUX1574_TI_datasheet.pdf`
(SCDS391C).

- **A side to the FM-1, B side to the RP2354.** With EN low, SEL low joins SxA to Dx and SEL high joins SxB
  (datasheet, table 1). A blank or crashed RP2354 therefore leaves the FM-1 in charge.
- **~EN tied low, only SEL switches.** EN is slow to turn on (12–35 µs). SEL is quick (160 ns typical, 350 ns max).
- **SEL pull-downs, 4.7k** (R33, R35). The chip's own are 6 MΩ, too weak to rely on. RP2350 erratum E9 (datasheet
  appendix D.5.1, A2 silicon) makes a floating input sit at about 2.2 V, which a pull-down weaker than 8.2k can't
  overcome. A reset RP2354 could then hold SEL above 1.2 V. JLCPCB doesn't say which silicon revision it ships.
- **Switch only between transfers** (LCD_CS high). R34 keeps the panel deselected during the change, which takes up to
  350 ns.
- **The card stays in SPI mode** for both hosts, so it needs no power cycle when it changes hands. DAT1 and DAT2 have
  pull-ups.

Rejected:

- TECH PUBLIC TPTMUX1574RSVR (C56302543): despite the name it has a different pinout and no ~EN, and its datasheet
  contradicts itself.
- 74CBTLV3257-type switches (any maker): a single FET per channel with no charge pump stops passing a high at about
  2.3–2.5 V on a 3.3 V supply, against the ST7789's VIH of 2.31 V.
- Audio switches (TS3A44159 and similar): tens to hundreds of pF.
- 74LVC157 / 257 muxes: one direction only, so no good for the card's data line.

Fallbacks with the same function: SN74CB3Q3257 (charge-pumped) or the TSSOP TMUX1574PWR (C2673443).

## The MCU and memory

**RP2354A** (C41378174) is the RP2350A in QFN-60 with 2 MB of flash inside: two Cortex-M33 cores at 150 MHz, 520 KB
SRAM, 3 PIO blocks. The support parts follow Raspberry Pi's "Hardware design with RP2350" (`docs/parts/rp2350/`). The
chip's corner of the board (its footprint, the core regulator's parts and their copper) is copied from their
RPI-RP2350A-MINIMAL_R4-S1 board (MIT, `../../CREDITS.md`).

| Part | Job |
|---|---|
| L1 3.3 µH, Abracon AOTA-B201610S3R3-101-T | The core regulator's inductor: VREG_LX → L1 → 1V1. Raspberry Pi's part, supplied with a polarity dot and all the same way round on the reel. The dot must be on pin 1 (1V1). Don't swap it for another inductor (their guide) |
| C10, C11 4.7 µF; R15 33 Ω + C12 4.7 µF | Regulator input and output; VREG_AVDD's RC filter |
| 100 nF × 11 | One per power pin (C13–C23) |
| Y1 ABM8-272-T3, C24 / C25 15 pF, R11 1k | The 12 MHz crystal, exactly as the guide (it's tuned for this part) |
| R10 1k | BOOTSEL, on QSPI_SS (the button is on the USB tab) |
| R16 10k, C26 100 nF | RUN's pull-up and cap (the RESET button is on the USB tab) |

**PSRAM: U11, APS6404L-3SQR-SN** (AP Memory, 8 MB, SOP-8, C5333729), as on the Pimoroni Pico Plus 2. It shares the
QSPI lines with the internal flash (the RP2350 datasheet allows a second device on the RP2354). **GPIO8**, the QMI's
chip select 1, selects it. Only GPIO0, 8, 19 or 47 can be (the SDK's `io_bank0.h`). At 3.3 V it is rated to 109 MHz.

R60 holds CE# deselected until firmware sets GPIO8 up. R60 is 2.2k because GPIO8 comes out of reset with its pull-down
on (36k minimum, RP2350 datasheet), and the APS6404L wants CE# within 200 mV of VDD from power-up until 150 µs after VDD
is stable. 2.2k gives 3.11 V at worst (10k gave 2.58 V). 1.8k would give more margin but is an Extended part. On the
first board, scope CE# and CLK against VDD on a cold boot.

### GPIO map

The firmware's copy is `firmware/addon/src/pins.h`.

| GPIO | Use |
|---|---|
| 0, 1 | Debug UART (TP16, TP17) |
| 2–5 | The LCD on SPI0 through U8: SCK, MOSI, D/C (a plain output), CS |
| 6, 7 | SEL_SD (U9), SEL_LCD (U8) |
| 8 | PSRAM chip select |
| 9, 11 | The mic (PDM): CLK (PIO side-set), DATA |
| 10, 23 | Free |
| 12–17, 28 | The expansion socket J7 (28 is ADC2) |
| 18 | LED (D1) |
| 19–22 | The FM-1's bus: LCD_CS (via R6), CLK (R4), MOSI (R5), J12-2 replies (R3). They are consecutive so the receiver reads CLK, MOSI and D/C with one `mov pins` (in_base = GPIO20). PIO0 is the receiver. PIO1 is the reply sender and the CS watcher (GPIO22's function is PIO1) |
| 24–27 | The card on SPI1 through U9: MISO, CS, CLK, MOSI |
| 29 | Card detect |

Each signal group uses the side of U3 that faces its destination: the card's SPI1 on the right towards U9, the
expansion lines from the bottom-left corner towards J7, and the mic's two on the left. A Pico 2 build (for bring-up)
keeps the card on GPIO12–15 and card detect on GPIO8, because a Pico 2 has no GPIO24, 25 or 29 on its header.

## Power

3.3 V comes from J12 pin 7 through JP1 (a bridged solder jumper), FB1 and an ideal diode, Q3. Cut JP1 to feed TP4 from
somewhere else.

**The ideal diode (Q3, Q4, R70)**, below J2 in the head, lets the FM-1's 3.3 V reach the board while nothing on the
board reaches J12-7. The USB tab's supply therefore can't try to power a switched-off FM-1. It repeats the tab's Q1 / Q2
circuit, all Basic parts:

- Q3 (AO3401A) runs from FB1's output (3V3_FB, its drain) to 3V3 (its source), with its body diode pointing from FM-1
  to board.
- Q4 (2N7002) has its gate on 3V3_FB (R71 and Q5 were added to this: see "The Q3 / Q4 latch, and its fix"). It pulls
  Q3's gate low whenever the FM-1's 3.3 V is there, so Q3 is fully on (about 10 mV at 160 mA). Without the FM-1's
  3.3 V, R70 (100k) holds Q3 off and its body diode blocks the board's rail.
- A Schottky would drop 0.3–0.45 V and leave the RP2350's USB below its 3.135 V minimum.

`sim/fm1_diode.sh` checks it in ngspice: 3.289 V at 160 mA from the FM-1, and about 10 pA back into J12-7 with the FM-1
off.

The LCD's own 3.3 V (J3 pin 4) stays straight on J12-7. The mic has its own bead and caps (FB2, C40, C41). There is no
5 V on the board.

### Budget

From the datasheets in `docs/parts/`, not measured:

| Load | Current at 3.3 V | Source |
|---|---|---|
| RP2354 | About 16 mA running `hello_usb` at 150 MHz. Allow 20–40 mA with both cores, PIO and DMA busy | RP2350 datasheet, table 1693 |
| PSRAM | 7 mA max reading or writing, 0.25 mA idle | APS6404L datasheet |
| Mic | 0.75 mA running (CLK 1.1–4.8 MHz), about 1 µA asleep (CLK stopped) | MSM261DDB019 datasheet |
| LED | About 1.3 mA when on | |
| Pull-ups, switches, inverter | Under 1 mA | |
| The card | 30–100 mA, more while writing; the same as on an m-card | |

The board adds about 25–50 mA to what an m-card draws, and up to about 160 mA in all with the card writing.

### Where J12-7's 3.3 V comes from

No FM-1 schematic has been published, so this is what's known:

- It is most likely the AC7911's own I/O rail (IOVDD), from its internal linear regulator off the battery. The
  community wiki's teardown of two units (`DX7 MB V07`) finds no separate 3.3 V regulator. U12 (ACC3610S, with a 0.1 Ω
  sense resistor by the USB-C port) looks like the battery charger. The two power inductors fit the SoC's DC-DC and the
  speaker amp's boost. U6 (SOT-23-6, marked `CHYu`) is unidentified
  ([fm1-dev wiki, Teardown](https://github.com/fm1-dev/wiki/blob/master/docs/Teardown.md)).
- JieLi's hardware design guide (`docs/soc-ac791n/_text/hardware-design-guide_20220212.txt`, IOVDD) says that rail comes
  from the internal LDO and can power outside parts when their load is small: **about 100 mA**. The power-supply notes
  (`power-supply-notes_V1.0.txt`) rate the LDO itself at about 250 mA and advise an external 3.3 V DC-DC for long
  running, because of heat. The datasheet's table gives IOVDD 2.1–3.5 V, tested at 200 mA.
- The voltage is 3.2 V by a reading of M-VAVE's code, and 3.5 V by a probe of a running unit
  ([fm1-dev wiki, Clocks and Power](https://github.com/fm1-dev/wiki/blob/master/docs/Clocks-and-Power.md)). At 3.2 V
  the board's rail is about 3.18 V after FB1 and Q3, above the RP2354's USB minimum (3.135 V) but not by much.
- That 100 mA or so is shared with what the FM-1 itself runs from IOVDD: the SoC's pins, the LCD, the 74HC595s, perhaps
  the key LEDs, and an m-card (which works there, writes included). This board adds 25–50 mA.
- Near empty, an internal linear regulator can't hold 3.2 V once the battery itself falls towards it. The PSRAM and
  card run down to about 2.7–3.0 V. The RP2354's VREG_AVDD (and USB_OTP_VDD, and VREG_VIN here, since it shares the 3V3
  rail) needs **3.135 V minimum, USB or not** (RP2350 datasheet, section 6.1.7: VREG_AVDD 3.135–3.63 V; VREG_VIN may go
  down to 2.7 V only as a separate supply). The RP2354 is therefore the first thing to stop, and the board may stop
  before the FM-1 does.

**Battery life.** The FM-1 draws up to about **200 mA from its battery while playing** (multimeter at the battery),
which is about 10 hours on its 2,000 mAh cell. That includes the speaker amp, the DAC and the SoC's core, which don't
run from IOVDD, so it doesn't say how much of J12-7 is spare. A linear regulator draws from the battery what it
delivers, so the board's 25–50 mA comes straight off the battery: about 225–250 mA in all, or roughly 8–9 hours, less
while the card writes.

### Result of the J12-7 test (2026-12-27)

On a real FM-1 with a full battery, J12-7 (read at U2-16) was 3.397 V idle and playing. With 38 ohm (about 89 mA) and
28.5 ohm (about 119 mA) loaded, it read 3.396 V. That is a 1 mV drop (about 0.01 ohm) and 0.23 V above the 3.16 V
needed, so **J12-7 can supply this board** and JP1 stays bridged.

Judge headroom at the board's rail (C3 / C12), not at J12-7: Q3 and FB1 take about 20 mV more, so J12-7 needs about
3.16 V to keep the rail above 3.135 V.

Over a full discharge (about 11 hours, playing loud) the rail was fine until the battery was nearly flat. The FM-1
shut off at a rail of 2.881 V. A 28.5 ohm load at that point took the rail to 2.5 V, because the regulator was in
dropout (source impedance about 3.8 ohm). So the rail is below the RP2354's 3.135 V (a minimum, not a cutoff) for the
last 5–10% of the charge, an estimate of about 30–60 minutes that wasn't recorded. The PSRAM and card are near or under
their 2.7 V then. The board falls back to an m-card (R33 / R35 and the watchdog), so the FM-1 keeps its screen and card.

The readings were taken at U2, a 74HC595 whose pin 16 is VCC and pin 8 GND (the m-card's own power tap,
`docs/fm1-board/j12/j12-wiring-points.png`). On the unit tested, U2-16 to J12-7 and U2's ground to J12's ground each
measured about 0.05 ohm. Check both continuities on each unit first, and mind pin 15 beside pin 16. The full procedure
and results are in [`human_todo.md`](../../human_todo.md).

**If another unit can't supply it:** cut JP1's bridge (a knife) and wire 3.3 V from an LDO to TP4. The LDO is not on the
board, and its input has to come from the FM-1's battery. Either solder to the battery connector's pads on the FM-1's
mainboard (the one place FMX would touch the FM-1), or use a Y-cable between the battery and its plug (an untested
idea). The battery runs from about 4.2 V down to about 3.3 V empty, so use a low-dropout part (about 0.1 V) to hold the
rail until the battery is nearly flat. Nothing in the layout changes. This is the only fallback planned.

## USB for programming

The **USB tab** snaps off the panel. It has:

- A USB-A plug made from the board's own edge (J4: four pads on a 12 mm tongue, no connector part).
- The BOOTSEL and RESET buttons.
- The supply for programming.

A 10-way 0.5 mm flat cable from the tab's J5 to the board's J6 connects it, so the board can be programmed and debugged
while it is in a running FM-1. SWD pads are on the tab too (TP20, TP21).

To program: hold BOOTSEL, tap RESET, and copy the `.uf2` to the drive that appears.

**The cable** is a straight 10-way 0.5 mm FFC with same-side contacts (type A), lying flat, contacts down at both ends
(both sockets are bottom-contact). J5 and J6 face each other in line and number their contacts from opposite ends, so a
flat cable joins J6's contact n to J5's contact 11 − n. J5 is wired by place for that, so each line meets itself. Don't
use an opposite-side (type B) cable, and don't twist it.

- J6 (board), pins 1–10: GND, 3V3, D−, D+, GND, BOOTSEL, RUN, SWCLK, SWDIO, Q4_G.
- J5 (tab), pins 1–10: Q4_G, SWDIO, SWCLK, RUN, BOOTSEL, GND, D+, D−, 3V3, GND.

Q4_G on J6-10 / J5-1 is not a ground (see the latch fix below).
Use J6 pins 1 and 5 for ground.

**Tab parts:**

- **The plug:** pads for VBUS, D−, D+ and GND at SparkFun's USB-A positions (`lib/usbplug.pretty`), with VBUS and GND
  longer so they meet first. Not yet checked against a real socket. A USB-A socket expects a 2.0–2.4 mm thick plug. The
  board is 1.6 mm (JLCPCB's Economic assembly takes 0.8–1.6 mm only), so the tongue needs a 0.5 mm shim (plastic or
  Kapton) on its back. LeadFree HASL is fine for occasional use. Use ENIG if the contacts wear.
- **ESD:** U6, an SRV05-4 array on D+ and D−, by the pads. Its supply pin (5) is left open (see "Booting with the tab
  on and no USB host"). The TVS still clamps, at its breakdown rather than near the rail.
- **D+ and D−** go through R12 and R13 on the main board: 22 Ω (Basic parts), where the design guide asks for 27 Ω,
  which only comes as an Extended part in 0402. USB full speed wants 28–44 Ω in all with the driver. Check enumeration
  on the first board, and fit 27 Ω on the same pads if it's marginal.
- **5 V to 3.3 V:** U7, an XC6206P332MR-G (C5446, Basic, 200 mA), fed from VBUS through D5 (a B5819W Schottky; see
  below). 200 mA is enough because USB powers the board only for programming and debugging, when the RP2354 draws
  20–40 mA. R73 (2.2k) on U7's output lets Q5's gate discharge.
- **Not back-feeding the FM-1:** U7's output joins the board's 3.3 V through an ideal diode, Q1 (AO3401A), switched by
  Q2 (2N7002) from VBUS. With USB in, Q1 is fully on (about 1 mV lost). Without it, R17 holds Q1 off and its body diode
  blocks the FM-1's 3.3 V from the regulator. `sim/usb_power.sh` checks it in ngspice. A Schottky would drop 0.3–0.45 V
  and leave the RP2350's USB below its 3.135 V minimum. Q2's gate comes straight from VBUS (not a divider) so Q1 stays
  on with a 2.5 V-threshold 2N7002 at 4.75 V USB.
- **U7's heat.** The XC6206 in SOT-23 is rated 250 mW for the IC alone (500 mW on a 40 × 40 mm test board, and this tab
  is far smaller). From 5 V it drops 1.7 V, so 160 mA with a card writing is 0.27 W, over the IC-only figure. Expect it
  to run hot or fold back its current if the card writes for long on USB power. It is fine for flashing and the console
  (20–40 mA, 50–70 mW).

**Which way to power it while programming** (JP1 bridged). Q1 keeps the FM-1's 3.3 V out of U7, and Q3 (see "Power")
keeps U7's out of the FM-1.

| Setup | What happens | OK? |
|---|---|---|
| Board out of the FM-1 (J2's cable unplugged), USB in | U7 powers the board alone (20–40 mA, up to about 160 mA with a card writing) | Yes: the way to flash it |
| Board in the FM-1, FM-1 **on**, USB in | Q5 holds Q3 off (below), so U7 powers the board alone. The FM-1's 3.3 V feeds only J12-7's own loads | Yes |
| Board in the FM-1, FM-1 **off**, USB in | U7 powers the board alone. Q3 is held off whatever order things happened in, so nothing reaches J12-7 (simulated: about 13 µA, the model's leakage; it was about 100 mA before the fix) | Yes |
| USB plugged in or pulled **while the FM-1 runs** | The rail hands over between the two supplies. In: 3.06 V for 0.2 ms. Out: 2.54 V for about 5 ms (simulated, `sim/power_events.sh`). Probably no reset (below), but the flash, PSRAM and card see under 2.7 V for those ms | Works, but avoid it during a card write |
| Tab attached, no USB host, FM-1 on | U7 stays off (U6 pin 5 open, D5) and the board runs from the FM-1 | Yes |

### USB power problems found in review, and the fixes

**The Q3 / Q4 latch, and its fix (issue #2).** A MOSFET conducts both ways once on. Q4's gate used to sense 3V3_FB, which
is Q3's own drain. With USB on the rail, Q3 held itself on after the FM-1's supply went away, and fed a switched-off
FM-1 through J12-7.

The fix makes the two supplies mutually exclusive. Q4's gate now comes from 3V3_FB through R71 (10k). The tab's Q5 (a
2N7002 with its gate on U7's output, which nothing on the board can drive) pulls it low through the cable's J6-10 /
J5-1 whenever the tab's 3.3 V is up. An old tab, or a ground clip on that pin, keeps Q3 off.

Simulated over the 2N7002's 1.0–2.5 V threshold, with the FM-1 at 3.2 and 3.3 V and fast and slow plugging: the FM-1
alone gives the rail 3.18 / 3.28 V, and USB gives 3.22 V. The cost is a rail dip when the tab is plugged in or out
*while the FM-1 runs* (numbers below). Every other fix using parts already on the board had a worse flaw: a half-on
2.5 V state, a 50 mV drop that left VREG_AVDD marginal, or an ideal-diode IC that only blocks above 0.5–1 A.

**A dip doesn't reset the RP2354 (probably).** As far as the datasheet goes, a dip below 3 V doesn't reset the chip.
The RP2350's brown-out detector watches DVDD, the core's own 1.1 V, at 0.946 V (section 7.6.2). Its power-on reset only
re-arms once VREG_AVDD has fallen below 0.87–1.26 V (7.6.3). The core regulator is specified down to a 2.7 V input, but
very likely holds DVDD well below that (not specified, not measured).

So in a dip to 2.5 V the chip probably runs on while its flash, the PSRAM and the card are under their 2.7 V minimum.
Reads may come back wrong and a card write may fail. That is why R73 is 2.2k (it keeps the worst such dip to about
5 ms), and why you shouldn't plug or pull USB while a card is being written. The 500 ms watchdog catches a hang.

**Unplugging USB with the FM-1 on (issue #4; fixed on the board, simulated, not measured).** A real unplug leaves VBUS
floating, where the simulation checks above drive it to 0 V. U7's output-to-input body diode plus Q1 / Q2 could then
hold VBUS near 2.1 V, with Q5 on and Q3 off. The board ran from Q3's body diode at about 2.56 V, below the RP2350's
VREG_VIN and VREG_AVDD minimum. `sim/usb_unplug.sh` reproduces the issue's numbers (2.566 V, VBUS 2.132 V) for the
board without the fix, across the 2N7002's threshold range. It also checks the two fixes now on the board:

1. A Schottky (D5, B5819W, C8598, SOD-123) in series from J4's VBUS to U7's input. Q2's divider (R18 / R19) then senses
   only J4's own VBUS, and nothing U7 or the board does can push back through U7's body diode. C50 sits behind it, on
   U7's input.
2. R73 from U7's output (TAB_3V3_USB) to GND, so Q5's gate has a way to discharge. R73 is **2.2k** (C25879, the same
   part as R60), which shortens the rail dip to about 5 ms for 1.5 mA more from USB. At 100k, with C51, Q5 stayed on
   for about 180 ms after the unplug and the rail sat at 2.54 V.

With both fixes the simulation passes (rail 3.197 V at 490 ms in all 12 threshold cases). Without R73 it fails in 9 of
12.

**R18 / R19 (issue #6)** are 1k / 10k, not 10k / 100k (same ratio). With D5's saturation current raised from 3 µA to
20 µA in `sim/usb_unplug.sh`, the old divider let D5's reverse leakage hold Q2 on after an unplug, and 8 of 12 cases
stayed at 2.565 V. At 1k / 10k all 12 recover to 3.197 V, and the four USB power tests still pass. The cost is about
0.41 mA from a 5 V host. Still to do on a real board: a warm unplug, and a host powering down slowly with the cable
attached.

**Booting with the tab on and no USB host (the same issue).** U6's pin 5 used to be on VBUS. Its steering diode carried
the RP2354's D+ pull-up (1.5k from the rail, enabled by TinyUSB regardless of VBUS) onto the VBUS net. That gave about
2.1 V on VBUS and left the rail stuck at about 2.56 V. **U6 pin 5 is now left open.** The TVS inside still clamps, at
its breakdown (about 6 V) instead of near the rail.

`sim/usb_boot_nohost.sh` counts the threshold cases (of 12) where the rail comes up right:

| Configuration | Cases OK |
|---|---|
| As first built (pin 5 on VBUS) | 1 |
| D5, pin 5 on VBUS | 1 |
| D5, pin 5 behind D5 | 3 |
| D5, pin 5 open (as built now) | 12 (3.194 V) |

None of this is measured on a board. To do: scope C3, C12, J4 VBUS and Q4_G for a second after an unplug, and at boot
with no host (a current-limited dummy host). Until then, program with J2 disconnected, take the tab ribbon off with
power off before using the FM-1, and avoid USB changes during card writes.

### Every power event, simulated

From `sim/power_events.sh`: generic FETs over the 2N7002's 1.0–2.5 V range, the FM-1 at 3.2 and 3.3 V, and assumed
FM-1 and host impedances. VREG_AVDD's worst case each time:

| Event | VREG_AVDD | Note |
|---|---|---|
| FM-1 on / off / off 20 ms and on | Normal; falls to 0 V after off | 34 mA peak (22 µC) flows back into J12-7 at switch-off, from the rail's caps before Q3 opens. Harmless |
| USB in, FM-1 running | 3.06 V for 0.2 ms | 2.83 V for 0.7 ms if the card is writing |
| USB out while the card writes, FM-1 running | 2.47 V for 5 ms | SD_VDD 2.25 V, so the write in hand may fail. If the RP2354 is writing, `sd_spi.c` waits 20 ms, re-initialises the card (checking it is the same card by its CID) and rewrites from the failed block, twice at most (issue #6; `tests/test_sd.c` and `test_storage.c` use a card that resets mid-write). R73 at 1k would only halve the dip's length, not its depth |
| USB out, FM-1 running | 2.54 V for 5 ms (R73 2.2k) | Probably no reset (above); flash, PSRAM and card are under 2.7 V for those ms. With R73 at 100k it lasted 180 ms |
| USB in / out, FM-1 off | Normal on USB; 0 V after out | |
| Card in (FM-1 or USB) | 3.15 V | SD_VDD dips to 2.2 V while the card's own caps charge. `storage.c` waits `STO_SETTLE_MS` (100 ms) after the socket last read empty before `sd_init` |
| Card writing 100 mA on the FM-1 | 3.131 V (FM-1 at 3.2 V) | 4 mV **under** 3.135 V once VREG_AVDD's 216 µA is drawn through R15 (issue #6; it was 3.139 V without). 3.143 V with a 0.10 Ω source. At 3.3 V from the FM-1 there is about 0.1 V of margin. See below |
| Card writing 200 mA (stress) | 3.106 V for the whole burst | SD_VDD 2.67 V |
| Card pulled mid-write | No overshoot (max 3.27 V) | |
| FM-1 switched off while the card writes | The rail falls about 2.5 V/ms | The write in hand is lost (an m-card in the FM-1 loses it too). A recording keeps what it synced, up to 1 s before |

**Where the card-write drop goes** (3.2 V FM-1, 140 mA into J12-7 at 45 ms): the FM-1's assumed 0.15 Ω takes 35 mV (it
carries the FM-1's own load too), the cable 11 mV, FB1 7 mV, Q3 3 mV and R15 7 mV. The board's own share is 17 mV, and
little of it can be recovered: R15 at 10 Ω gives 3.136 V, and R15 at 0 Ω only 3.139 V, since the rail itself sits at
3.139 V. So R15 stays at the reference design's 33 Ω, and the margin depends on the FM-1's supply voltage and
impedance. During real writes, scope J12-7, C3, C12 and J1.4 (issue #6). Until then `sim/power_events.sh` reports this
case as KNOWN.

Open for the bench: the FM-1's own source impedance (assumed 0.15 ohm plus 0.08 ohm of cable) decides the card-write
margin, and so does what the RP2354 actually does between 2.7 V and its brown-out (`human_todo.md`, section 2).

`sim/usb_power.sh` checks the regulator side (the rail on USB, and no current back into U7 without it), and
`sim/fm1_diode.sh` checks the FM-1 side.

## The mic

**U5, MEMSensing MSM261DDB019** (C51928210): a PDM MEMS mic with 66 dB(A) SNR, -26 dBFS sensitivity, 120 dB SPL
acoustic overload and a bottom port, in a 3.5 × 2.65 mm LGA-5 (`../../docs/parts/MSM261DDB019_datasheet.pdf`). It
replaced the TDK ICS-43432 (C574021, an I²S mic with 65 dBA SNR, `../../docs/parts/ICS-43432_datasheet.pdf`), which
cost $8.48 against $0.71 and was the board's dearest part, for a mic no quieter. It is still an Extended part, with
Economic assembly.

- L/R is tied to GND (the left channel: DATA changes after CLK falls, and the RP2354 takes it as CLK rises).
- Its supply is FB2, with C40 (1 µF) and C41 (100 nF) by its VDD, which covers the datasheet's 0.1 µF.
- R40 (100k) pulls DATA down. The datasheet asks for nothing, but the line floats while CLK is high and whenever the
  mic sleeps. On A2 silicon a 100k pull-down can't hold it at 0 then (erratum E9, above: the pin sits near 2.2 V
  against anything weaker than 8.2k). That doesn't matter, because the RP2354 only samples DATA while the mic drives
  it, at the end of CLK's low half.

### PDM and decoding

Code: `firmware/addon/src/pdm_rx.pio` and `pdm.c`.

- The RP2354 makes CLK at 64 × the FM-1's rate, 2.8235 MHz (PIO2 at 150 MHz / 26.5625, two instructions a CLK; the
  mic's standard mode is 1.1–4.8 MHz). It takes one bit per CLK into a 32 KiB DMA ring.
- Core 0 turns 64 bits into a sample: a sinc⁴ filter by 16 (byte tables), a 96-tap low-pass by 4 (flat to 16 kHz,
  −6 dB at 20 kHz, 70 dB down from 24 kHz), and a 7 Hz DC block. This takes about 15% of core 0 while the mic runs.
- Full scale matches the old 24-bit word, so the FM-1's gain shift is unchanged.
- The mic needs up to 20 ms after its supply comes up (power-up time 6–20 ms) and up to 20 ms to wake when CLK starts
  (a mode change takes 10 ms at most). The first 30 ms of samples after each start are thrown away.
- With CLK stopped (PIO off, CLK low, under 50 kHz) the mic sleeps at about 1 µA.
- Pins: CLK on GPIO9, DATA on GPIO11. GPIO10 (the old WS) is free.

### Sound path

The mic sits by the card socket and hears through the case's bottom wall:

1. A 0.5 mm hole through the board under the mic's 0.325 mm port (the footprint's own), at the same place as the
   ICS-43432's. The MSM261DDB019 sits turned 180°, its port 1.04 mm from its end, on the old port.
2. A sealed sound channel in the printed tray, from the hole to the bottom wall. `../tray/sd-mic-tray.scad` is
   Optimist's tray with a tunnel cut through its 0.8 mm floor:
   - an inlet under the hole at u 75.29, v 3.54;
   - a 1.2 × 0.4 mm tunnel 0.2–0.6 mm above the tray's base, about 5.4 mm long, leaving the floor's bottom end at
     v −1.9;
   - the board goes in from above rather than sliding in as on Optimist, because J6 and the widened neck would hit a
     right rail. Its left edge goes under the left rail's lip, and its right edge is held by two gentle snap clips at
     v 0–16, short of J6;
   - a pocket in the floor clears a hand-fitted C35.
3. A hole in the case's bottom wall where the tunnel comes out, beside the card slot (about 1 mm, at u 75.3).
4. A seal at each joint, or the mic hears the inside of the case and the speaker: a ring of thin double-sided tape
   (0.1 mm, with a 1 mm hole) between the board and the inlet, and a bead of non-hardening putty or silicone between
   the floor's end and the wall (a gap of about 0.2 mm, round the tunnel's mouth).

The path (the board's 1.6 mm hole and the tunnel, about 7 mm in all, closed at the mic) resonates at about
c / 4L ≈ 12 kHz. Expect a treble peak there, which firmware can EQ out. It is untested: print it and listen.

Inserting or ejecting the card will be loud. The speaker's position relative to the bottom wall hasn't been checked.

**A line-in** is on the expansion breakout, as footprints only (see "The expansion port"). A proper stereo line-in would
need a codec. The likely route is an ES8311 (C962342) on the expansion pins as an add-on. The PCM1821 ADC considered
first had no stock; its symbol is kept in `../symbols/local/`.

## The expansion port

J7 brings out spare GPIOs on a 10-way 0.5 mm socket, in the order the lines leave U3 so none crosses another:

| Pin | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
|---|---|---|---|---|---|---|---|---|---|---|
| Signal | GND | 3V3 | GPIO28 / ADC2 | GPIO17 | GPIO16 | GPIO15 | GPIO14 | GPIO13 | GPIO12 | GND |

Alternate functions: GPIO12 / 13 and 16 / 17 can be UART0 or I²C0, GPIO14 / 15 I²C1 or UART0, GPIO12–15 also SPI1, and
GPIO28 ADC2 or UART0's TX. That is enough for a line-in ADC (I²S on any four) and MIDI in and out, as an add-on.

The **expansion breakout** snaps off the panel. J8, the same socket, takes a cable from J7, and J9 brings the pins out
on 2.54 mm holes in J7's order, labelled. The cable is the same kind as the USB tab's (straight, type A, lying flat).
J7 and J8 face each other and number from opposite ends, so J8 is wired by place, its contact m meeting J7's 11 − m. A
fold that turns the cable over needs a type B cable instead.

J9 isn't assembled: solder a header or wires. Its pin labels and the "EXP" name are on the breakout's back, mirrored,
where the header's pins are soldered.

**Line-in, jack not fitted.** The breakout has a mono line-in on GPIO28 / ADC2. Its five passives are assembled (Basic
parts, under a cent each; lift them off to use GPIO28 for something else). The jack, J10, isn't, and is out of the BOM
and the placement file like J9. Solder one on for a line-in.

| Part | What | LCSC |
|---|---|---|
| J10 | 3.5 mm TRS jack, SMD, opening at the breakout's top edge: 1 sleeve (GND), 2 ring, 3 tip. **Not fitted** | HC-PJ-313D-B-SMT, C7501802 (order it yourself) |
| R80, R81 10k | Mix the tip and the ring to mono | C25744 |
| C80 1 µF | Couples the mix onto ADC2 (with R82 / R83, a 3.2 Hz high-pass) | C52923 |
| R82, R83 100k | Bias ADC2 at 1.65 V, half of 3.3 V | C25741 |

Line level (up to about 2 V peak to peak) swings around 1.65 V within the ADC's 0–3.3 V. The RP2350's ADC gives about
9 effective bits at up to 500 ksps: a lo-fi line-in, good for sampling, not hi-fi. R82 / R83 also bias J9's A2 (and
GPIO28) at 1.65 V through 50k, and C80 hangs off it. To use GPIO28 as anything else, lift R82, R83 and C80. No firmware
reads the line-in yet.

## Firmware

| | |
|---|---|
| RP2354 | `firmware/addon/` (see its README). m-card mode, the knock (a 1 s lease) and the ops, the mic, display mode, the switches (changed between transfers only), a watchdog, and a debug console on USB and UART (its switch keys are a build option). The card on the RP2354's side uses our own SPI-mode driver and FatFs R0.15, or a USB drive (off by default; one owner at a time). The PSRAM is on QMI window 1 (75 MHz, 8 MB at 0x11000000) |
| FM-1 side | `firmware/common/`: the protocol (`fmx_proto.h`) and a client for FM-1 firmware (`fmx_client.c`), with an example |

**Handing the card back.** It happens only when the RP2354 has let go of the card:

- a multi-block transfer has ended at a block boundary;
- the drive's queued write has finished;
- FatFs has unmounted, or the USB host has been told "medium not present";
- the card is idle with CRC checking off (as the FM-1 found it);
- SPI1's pins are released.

U9 moves after that, at the next gap in LCD_CS. Until then, `FMX_OP_ID`'s state keeps `FMX_ST_CARD` set, and the FM-1
waits for it to clear (`fmx_card_wait`) before remounting.

**Cores.** Core 0 runs the bus loop, the mic and the console. Core 1 runs the storage side and TinyUSB, so the card's
waits (an init of up to 1 s, a 250 ms busy) never hold up the protocol or the lease. USB has the console (CDC), the
drive (MSC) and picotool's reset interface.

**The card's files and the PSRAM** (`FMX_OP_FS`, F9h, and `FMX_OP_MEM_WRITE`, FBh). With the card on the RP2354's side
and FatFs owning it, FM-1 firmware can ask the RP2354 to:

- list a directory;
- load a file into the PSRAM, or save PSRAM to a file;
- record the mic to a WAV;
- edit (trim) a WAV that's in PSRAM;
- read the PSRAM back over the LCD bus (256 bytes a read, 128 a write).

Op numbers are nearly used up, so `FMX_OP_FS` is one op with a fixed 52-byte sub-command block (paths are 32-byte
NUL-padded fields).

The work runs on core 1 a chunk (4 KiB) at a time and never holds up the bus. The FM-1 polls a status reply until the
job is done. Only one job runs at a time, and a command that can't be taken is refused at once with an error code.

A recording goes through a ring in PSRAM (or in SRAM without it: 2.97 s with PSRAM, 0.74 s without, as slack for the
card's latency).

A hand-back (`FMX_OP_CARD` 0, a new knock, the lease running out, or a card pulled) ends the job first. A recording is
finished with its WAV header written, a LOAD or SAVE stops at a chunk, and files are closed. Then FatFs unmounts and U9
goes back as before. The PSRAM's contents survive a hand-back (FM-1 firmware frees them with `FMX_FS_RESET` at start).

**Not written yet:**

- S/PDIF out on GPIO19.
- DMA for the card's blocks.
- WAV edits beyond trim (gain, fade, reverse: numbers reserved).
- Anything measured on a real board. The storage jobs, the recorder's ring and the 261-byte reply are host tested only.

## Board layout

The panel is 47.4 × 78.2 mm, with three boards joined by mouse bites:

- **The main board** uses Optimist v7's outline: a 78.2 × 25.4 mm body to the right of the battery, a head under the
  FM-1's jacks, and a seat round the cover's pole. It is widened 6 mm on the right at the neck and head. The widening
  was first **estimated from a photo** of an installed Optimist board (`NECK_W` in `layout_pcb.py`) and has since been
  measured on a real FM-1 (`human_todo.md`).
- **The USB tab** sits beside the body's right edge, its tongue pointing down, joined to the body by two bridges.
- **The expansion breakout** (14 × 30 mm) sits above the tab (2 mm clear of it), right of the neck, joined to the neck
  by two bridges along its 30 mm side.

Each snap-off board hangs on one straight row of bridges, because a part held on two sides breaks at two angles. Check
after assembly that J8 (0.5 mm pitch) came out well, since the breakout is held on one side only.

The mouse-bite holes (0.5 mm, 0.8 mm pitch, on 3 mm bridges) sit on the main board's side of each joint, so its edge
breaks clean and the rough stubs stay on the snap-off boards. If the neck turns out to be a tight fit, sand its two
break points flush.

- **Four layers, 1.6 mm:** signals on top and bottom, GND on In1, 3V3 on In2 (JLCPCB's standard stackup). All parts are
  on the top. Only test pads, JP1 and C35 (a spare bypass at J1.4, not fitted) are on the bottom. A 100 nF 0603 comes
  fitted on the expansion breakout as C36, connected to nothing, for moving across by hand if wanted. The snap-off
  boards have planes of their own nets, 0.5 mm inside their edges and clear of the bridges: the USB tab's TAB_GND on In1
  and In2, and the breakout's BRK_GND on In1 and BRK_3V3 on In2.
- **Fixed places:**
  - J1 (the card) is at Optimist v7's position, its opening on the bottom wall.
  - J2 and J3 are at the same x, 13.96 mm apart, so the cable from J12 runs straight over J3 (a flat cable can't bend
    sideways).
  - J3's opening is flush with the top edge, against the back of the jacks, as on m-card (built). The LCD's flex is
    bonded to the panel and only just reaches, so J3 sits as high as it can. Optimist v6 (built) had it 0.16 mm
    lower, and v7 (never built) 0.76 mm lower.
  - U8 is in the widened head beside them, the mic left of the card by the bottom wall, and the crystal below
    XIN / XOUT.
- **The RP2354's corner** (the QFN with its thermal vias, L1, C10–C12, R15 and their copper) is copied from Raspberry
  Pi's board and locked. A fixed 1V1 ring on the bottom joins their four 1V1 vias under the chip.
- **Decoupling caps** sit just outside their pins, each with locked copper: a short track to its pin, and a via to the
  plane by each pad (`DECAP` in `layout_pcb.py`). Freerouting only knows nets, so without this it would join a cap and
  its pin through the planes, each with its own via.
- **Vias** have a 0.3 mm hole and 0.45 mm pad, JLCPCB's smallest at the standard price. Raspberry Pi's 18 vias keep
  their 0.6 mm pads, drilled 0.3 mm (theirs are 0.25 mm, which costs extra). **Test pads** are 0.8 mm (our own
  footprint), and the tab's SWD pads 1.0 mm.
- **Rules:** 0.127 mm clearance, 0.15 mm tracks (0.1 mm minimum), 0.3 mm from the board edge, and 0.3 mm tracks for the
  Power netclass (GND, 3V3, 1V1, the FM-1's 3.3 V through 3V3_FB, SD_VDD, the tab's supplies). KiCad's DRC reads them
  from the `.kicad_pro`, and Freerouting from the `.dsn`.

**Routing.** The board was generated by `layout_pcb.py place` and is now hand-edited, so don't rerun `place` or plain
`pcb.sh`. Route by hand, or with `../tools/pcb.sh hardware/sd-mic-board route`, which runs Freerouting on the board as
saved.

The `.dsn` for Freerouting must come from `layout_pcb.py dsn`, not KiCad's own Specctra export. KiCad's export leaves
out what this board needs: In1 / In2 as power layers (vias only, no tracks), keep-outs under the RP2354 and over
Raspberry Pi's copper, a band along every edge, and a ring round the mic's sound hole.

After routing, `finish` adds the ground pours and stitching vias, and `prune_dangling.py` deletes copper that connects
nothing.

**DRC warnings that stay (13):** narrow copper where Raspberry Pi's paired vias touch (same net, harmless), silkscreen
clipped by the board edge and by pads, and J10's and C35's footprints differing from the library's (their paste is
removed on the board, since neither is fitted).

## Ordering (JLCPCB)

`../tools/fab.sh hardware/sd-mic-board` writes `fab/` (the Gerber zip, `bom.csv` and `cpl.csv`) after its checks:
schematic current, ERC, DRC on the board as saved, `board_checks.py`, and `gerber_hole_check.py` on the Gerbers
themselves. See [`README.md`](README.md), "Ordering from JLCPCB". A pre-push hook stops a push whose fab files are
stale.

Order 4 layers, 1.6 mm, LeadFree HASL (OSP forces Standard assembly), Economic assembly, top side.

**Placement corrections.** JLCPCB places each part from LCSC's footprint, whose 0° can differ from KiCad's. `fab.sh`
compares the two pad by pad (`jlcpcb_tool`'s `jlc_cpl.py`) and turns 11 parts: Q1–Q5, U7 and U10 by 180°, and U6, U8,
U9 and U11 by 270°. D5 needs no turn (its cathode is on pad 1 in both; checked in JLCPCB's preview).

`jlc_cpl_fix.json` adds what pads can't show: **L1 turned 180°**, because LCSC's footprint puts its polarity dot at its
pad 2 and Raspberry Pi needs the dot on 1V1. D1 (the LED) needs no turn, since KiCad and LCSC number its pads the other
way round, which the tool pairs by pin name. Check both in JLCPCB's assembly preview.

**Parts (priced 2026-12-15):** about $11.23 a board at 5 boards. D5 and R73, added since, are Basic parts of a cent or
two. The PSRAM ($4.27), the TMUX1574s ($1.60 each) and the RP2354A ($1.25) are most of it. The mic is $0.71.

There are 10 Extended part types (about $3 each in feeder fees, once per order): the RP2354A, the PSRAM, the mic, the
crystal, L1, the TMUX1574, the 74LVC1G04, the card socket and the two FPC socket types. Every 0402 passive is a Basic
part except 150 Ω (Preferred Extended). The 27 Ω USB resistors, the LED and the beads are 0603 (no Basic 0402).

`python3 ../tools/jlcpcb_tool/jlc_lookup.py --cost bom.csv 5` prices the board from the live catalogue and flags short
stock. Low stock to watch: J3's socket (C3446068) and the TMUX1574 (C2673120, 600 in stock; each board needs two).

Board price: JLCPCB's 4-layer prices step at 50 × 50 mm and 100 × 100 mm. The panel is between the two, so a small
order costs the same whatever its exact size.

## Compared with m-accelerator

jvitkauskas's m-accelerator (github.com/jvitkauskas/m-accelerator, D0.2) carries a Pimoroni Pico Plus 2 for the same
job. This board supports what his app notes ask for: the same four host lines after a handoff (J12-2 to -5), S/PDIF
back on PC7, 8 MB of PSRAM, the card and the LCD on separate SPI blocks, and the mic (on the board, where his has a
header).

Differences:

- 2 MB of flash against 16 (he's fine with it).
- Our RP2354 runs from J12-7, where his Pico has its own USB supply.
- Different GPIO numbers.
- His U6 is a gate that isolates his Pico from the FM-1's bus until asked. Ours doesn't need one, because the RP2354 is
  always powered with the FM-1.

The protocol and the companion-program model are still to agree (`../../todo.md`).

## Open questions

1. The neck's fit with a real board and the printed tray ("Board layout"). The widths are measured; see `human_todo.md`.
2. The FM-1's real LCD clock, reported as both about 12 MHz and 60 MHz. The addon doesn't depend on it: the knock and
   the ops go out at a slow clock the FM-1 sets for them (10 MHz or less), and the panel's own traffic is only garbled
   in the receiver. Still to check on the first board: the receiver's and the reply sender's margins at 10 MHz through
   R3–R6. The first driven reply bit comes up to 5 PIO cycles (33 ns) after SCK falls, so each phase of the read clock
   needs 40 ns or more.
3. J12 pins 6, 8 and 9: still unprobed.
4. The mic's sound channel (`../tray/sd-mic-tray.scad`): unprinted and untested.
5. The firmware's storage side, on the first board:
   - the card at 12.5 MHz from the RP2354 through U9's B side (`SD_HZ_MAX`);
   - the TF-01A's card-detect level;
   - whether the FM-1's card driver takes the card back as the RP2354 leaves it (idle, CRC off, no new init);
   - the PSRAM's RXDELAY at 75 MHz, and the 38h quad write in QPI mode (the datasheet lists 38h under SPI mode only;
     02h is the fallback);
   - whether a 12.5 MHz card keeps up with a recording (88 KB/s plus FatFs's overhead) through a worst-case 250 ms
     busy (the ring is sized for it: 0.74 s in SRAM, 2.97 s in PSRAM);
   - whether core 0 copies a 256-byte `MEM_READ` reply out of the PSRAM within the 50 µs read delay (estimated at about
     10 µs; a late reply is dropped and the FM-1 asks again).

## Licence

m-card is CC0. Optimist's hardware is GPL-3.0, and this board copies its footprints and outline, so the board's
hardware is GPL-3.0. Raspberry Pi's minimal-board parts are MIT. See `../../CREDITS.md`.

## Files

| File | |
|---|---|
| `netlist.py` | Parts and nets: edit this |
| `layout.py` | Where the parts go on the schematic sheet |
| `sd-mic-board.kicad_sch`, `nets.txt`, `bom.csv` | Generated by `../tools/make_schematic.py`. Don't hand-edit |
| `layout_pcb.py` | The PCB: `place` (outline, parts, the copied corner, the decoupling copper), `dsn` (Freerouting's input from the board as saved), `finish` (routes in, pours, stitching). Usually run through `../tools/pcb.sh` |
| `sd-mic-board.kicad_pcb` | The board, hand-edited since placement |
| `jlc_cpl.json`, `jlc_cpl_fix.json` | Placement corrections for JLCPCB (by the tool, by hand) |
| `lib/` | Footprints: `rpi.pretty` (Raspberry Pi, MIT), `sdboard.pretty` (Optimist, GPL-3.0), `fmx.pretty` and `usbplug.pretty` (ours and EasyEDA's); `rpi_corner.json` (the copied regulator corner) |
| `sim/` | The two power paths in ngspice: the USB tab's (`usb_power.sh`) and the FM-1's ideal diode (`fm1_diode.sh`) |
| `../symbols/` | KiCad's symbols as copies (flattened where KiCad's `extends` another), and ours in `local/` |
