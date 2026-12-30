# FM-1 measurements for the SD board

Measurements from a real FM-1 (calipers, the user, 2026-10-25), and what is still read off a photo. The board
(`make_board.py`) uses these, each as a constant. The letters are those of `what-to-measure.pdf`.

## Measured

| | What | Value |
|---|---|---|
| | The back cover's poles for the screws, high | 6.8 mm ("7 mm is fine") |
| | The two poles in the board's area, between their facing edges (45 - 6.9 = 38.1) | 38.1 mm |
| a | The lower screw hole's centre to the FM-1 board's left edge | 3.4 mm |
| b | The upper screw hole's centre to the board's left edge ("logically 3.4 too") | 3.4 mm |
| c | The upper screw hole's centre to the board's top edge ("about, hard: it is curved") | 3.4 mm |
| d | The upper screw hole to the lower one, centre to centre, on the board | 46.1 mm |
| e | The screw holes' diameter in the board ("hard to measure, about") | 2.5 mm |
| f | The board's left edge to the first part on the back (the diodes D42, D43) | 10.5 mm |
| g | The lower screw hole's centre to the board's bottom edge | 40.8 mm |
| h | The board's left edge to the outside of the case's wall | 2.5 mm |
| i | A pole's outside diameter | 6.9 mm |
| j | Pole to pole, centre to centre, on the cover | 45 mm |
| | The case's wall to the battery | 12 mm |
| | The case's wall's inside to the battery, the battery moved as far as it goes | 14 mm |
| | The board's left edge to the battery (moved) | 10.4 mm |

## Measured: the corner by the battery's leads (sheet 2)

| | What | Value |
|---|---|---|
| k | The board's left edge to the battery's right side | 72.6 mm |
| l | The hole by the battery's corner (a pole of the cover): its centre to the board's left edge | **75 mm** (the test fit; 78 mm from the photo) |
| m | The same hole's centre to the board's bottom edge | 40 mm |
| n | The battery's bottom side to the board's bottom edge ("approx, the battery is not straight") | 8 mm |
| o | The battery's right side to the battery plug's left side (sheet 3: to the plug's leftmost point, about) | 30 mm (sheet 2: 28) |
| p | The plug's lowest point to the board's bottom edge (sheet 3, about) | 23.5 mm (sheet 2: 24) |
| q | The gap between the two black jacks | 5.5 to 6 mm |
| r | The board's left edge to the middle of that gap | 90 mm |
| s | Between the jacks: the board's top edge to the wall's inside ("zero, but I would dig there") | 0 mm |
| t | The tallest on the cable's way: the battery, about 6 mm; the cover's inside is tapered along its edges (a 4 mm band, a couple of mm lower) | 6 mm |
| w1 | The white speaker plug's left side (first taken for a switch) to the board's left edge | 85.6 mm |
| w2 | The white speaker plug's lower end to the board's bottom edge | 44 mm |
| x | Below the plug: the board's bottom edge to the OUTSIDE of the case's bottom wall (about) | 3 mm |
| | The cover's pole by the battery plug, high | about 6 mm |
| | The battery's cable crosses over the board: about 8 mm wide, some 10 mm below the speaker plug | 30 to 38 mm up |
| | The LCD's cable can reach a splitter's socket about 3 to 4 mm above J12 (the user: "it would totally work") | yes |
| v | The 6-pin cable (about 3.5 mm wide) fits between the jacks beside the LCD's cable (the user) | yes |
| A | Sheet 4: from the board's top edge down the back, as far as the LCD cable's end reaches | 40 mm (to 50.3 mm up, the board's top edge at 90.3: c + d + g) |
| B | The LCD cable's middle there, from the board's left edge | 90 mm |
| | Re-checked by the user: the LCD cable "can just about reach the back of the jack ... tight". Put the LCD socket as close to the audio jacks as possible (the jacks end 13.5 mm below the top edge, F) | supersedes A |
| | The LCD cable comes between the two black jacks (at 90 mm); its socket's cable side right against the jacks' back end: it reaches (the user, checked on the FM-1) | yes |
| | The cable from J12 comes between the right black jack and the USB socket; the 5.5 mm cable fits there (the user, checked) | yes |
| | Contacts (the user): J12 is bottom-contact. The LCD cable reaches our board straight from the LCD, so its contacts face UP there. The cables bought are 80 mm type A. Ruling: single-sided sockets, J3 top-contact, J2's face picked after the breakout's mirror check | J3 top contact; J2 after the breakout |
| C | The speaker plug's top end, from the board's bottom edge | 51 mm (so the plug is 44 to 51 mm up) |
| D | The speaker plug's right side, from the board's left edge | 90 mm (so 85.6 to 90 mm across) |
| E | Free right of the speaker plug, to the nearest part | 11 mm (to 101 mm) |
| F | The board's top edge down to the jacks' lower end | 13.5 mm (the jacks from 76.8 mm up) |
| u | J12's top side to the board's edge at the jacks (the user: "to the top of the board"; the photos put J12 about 37 mm from the jacks' edge, 53 from the LEDs' edge) | 35 mm |
| | So the 6-pin cable: 35 on the front + about 5 round the edge (the user) + about 54 down the back to J2 = about 94 mm: a standard 10 cm cable (6 mm slack) | |
| | J12: the LCD's cable is 5.5 mm wide, 10 pins (the user): so 0.5 mm pitch (a standard 10-pin 0.5 mm cable is 5.5 mm wide) | 10 pins, 0.5 mm |
| | J12: the LCD cable's contacts face the FM-1 board (the user): J12 is bottom-contact; a cable round the edge keeps them facing the board, so type A (same side) | bottom contact |
| | J12: pin map (chip pins 29 to 32, 3.3 V, ground) | not measured yet: needs a 10-pin breakout (on order) and a pin-finder firmware (to build once the breakout arrives) |
| | Where the card goes through the bottom wall: the card's left side from the left wall's INSIDE (pegs that close the case's bottom stand left and right of it) | 81.7 mm (80.1 from the board's left edge), with the socket centred on the board (the user) |

## Measured: FMX's neck and head (2026-12-27)

On the bare FM-1, with calipers, from the board's own left and bottom edges. The photo `measure-neck-and-head.png`
shows where; its positions are by eye. FMX's outline (`layout_pcb.py`): the neck's right edge at 102.76 mm across up
to 72 mm, and the head (Optimist's) 82.4 to 96.76 across and 51.5 to 76.7 up.

| | What | Value |
|---|---|---|
| N1 | Left edge to the left side of C52 / R25 (right of the speaker plug) | 96.2 mm |
| N1b | Left edge to their right side | 101.35 mm |
| N2 | Left edge to the right side of the 10 V electrolytic cap | 83.69 mm as found; **82.36 mm** after bending the cap over (the head's edge is 82.4) |
| N3 | Bottom edge to the cap's top end | 70.44 mm |
| N4 | Left edge to the left side of the USB-C socket | 103.92 mm |
| H1 | Height of the cap | 5.3 mm |
| H2 | Height of the white speaker plug | 4.28 mm |
| H3 | Height of C52 / R25 | 0.64 mm |

- The head's top-left corner would sit over the cap (N2 83.69 > 82.4). Optimist's head has the same outline and fits
  in a photo of an installed board, with the cap just left of the edge. With the cap bent over to 82.36 mm it
  clears by 0.04 mm, no margin. Decision: it fits, so no notch and no layout change. Check with the tray print.
- The neck is 6 mm wider than Optimist's (which has no such strip) and passes over C52 / R25 (96.2 to 101.35 mm,
  inside 96.76 to 102.76). The parts are 0.64 mm tall under a 0.8 mm hover, leaving 0.16 mm, if the board really
  hovers at 0.8 mm there (the tray's job). Open: keep the strip (Kapton over the underside's exposed copper there,
  and no tray floor or a pocket under the strip), or narrow `NECK_W`.
- N4: the neck's edge clears the USB-C socket by 1.16 mm. H1 and H2 are beside the board, not under it.

## How the board uses them (v5)

v5 is v4's lower part, plus a column and a head under the jacks. All positions are from the FM-1 board's left and bottom edges.

- **Lower part.** The board spans 71.4 to 96.8 mm across (25.4 mm wide at the bottom) and from 1.5 mm below the
  bottom edge (into the gap to the wall) up to 40 mm, the pole's centre. That is 4 mm under the speaker plug (w2),
  which the board must not rest against (the user). Its left edge is 3 mm further left than first planned because the
  test fit put the cover's pole at 75 mm (l) and showed that much room by the battery. The tray's rail is 0.6 mm clear
  of the battery (k), and the board ends 0.5 mm past the card socket (the user).
- **Pole.** The cover's pole (l, m; 6.9 mm, i) sits in a half-round seat in the board's top left, 0.6 mm play.
- **Card socket.** It is in the board's middle (the user). The card's left side is at 80.1 mm (81.7 mm from the
  wall's inside, taking the wall's inside as 1.6 mm out from h and the left-wall figures). The card is taken as
  centred in its socket (UNMEASURED: check on the mockup). The socket's front, and the latched card's end, are 0.5 mm
  past the case's outside (x + 0.5 = 3.5 mm below the board's bottom edge).
- **Tray** (`make_tray.py`, `sd-tray.stl`). The board slides into a printed tray: a 0.8 mm floor, a rail with a groove
  along each side (the board 22.4 mm wide), a collar round the pole that stops it, and posts toward the cover. Only
  the collar and three posts reach up (all 5.6 mm, as the pole is 6; rail-wide, long along the rails, clear of the
  cover's edge band and the cable's). The collar's outside reaches 70.35 mm across: check this on the print. The rails
  stand 3.35 mm. The battery's cable passes over, between the posts (24 to 40 mm up). In its band the parts stand at
  most 4.4 mm with the floor, leaving about 1.6 to 2.3 mm under the cover.
- **Cover's edge band** (t, about 4.8 mm left, taken). The floor, the board and the socket stand 4.25 mm there.
- **Column and head.** The column runs up the right of the speaker plug, from 91.5 to 96.8 mm across (1.5 mm clear of
  the speaker plug, to pass between the plugs). It ends in a head under the jacks, 82.4 to 96.8 mm across and from
  51.5 mm up (above the speaker plug) to 76.7 mm (the jacks start at 76.8). There is no tray there, because parts of
  the FM-1 are under it: the board hovers 0.8 mm up, on the tray floor's thickness. The photo put the 10 V capacitor
  near 78 to 84.7 across and 63 to 74 up: check the head's top-left corner against it on the mockup.
- **J3** (the LCD's socket) is at 86.5 mm across, 3.5 mm left of B, with the cable side against the jacks (the user).
  The LCD cable reaches it (tested by the user on the FM-1).
- **J2** (from J12) is at 92.4 mm across and 57 mm up, below J3. The cable from J12 is 80 mm (the user), and its path
  is about 35 + 5 + 32 = 72 mm.
- **Rejected: v3** (an L along the left edge). It did not fit, with only 10.4 mm free beside the battery. It is in git (5af03500).

## Still unmeasured

| What | In make_board.py |
|---|---|
| Where the card sits across its socket (taken as centred) | `CARD_C` |
| The bottom wall's inside (taken 1.6 mm out, as the left wall's) | `V0`, `CARD_L` |
| u, v: the room beside the LCD's cable between the jacks, for the flat cable | (the tap board) |

A 3D-printed mockup (`mockup-printable.stl`, one piece) or the 1:1 template (`template-1to1.pdf`, printed at
100 %) checks the fit. `make_fab.sh` writes both.
