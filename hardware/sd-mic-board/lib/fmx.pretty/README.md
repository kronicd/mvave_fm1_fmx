`MIC-LGA-5_3.5x2.65mm_MSM261DDB019`: MEMSensing's MSM261DDB019 PDM mic (LCSC C51928210). The footprint is JLCPCB /
EasyEDA's (`RHLGA-5L_L3.5-W2.7-P0.82-MSM261DDB019`), converted by easyeda2kicad. The datasheet gives no land pattern, so
I checked it against the datasheet's bottom view (page 10):
- Four 0.725 x 0.522 mm pads (1 DATA, 2 L/R, 4 CLK, 5 VDD), 0.95 mm apart in x and 0.822 mm in y. EasyEDA's pads are
  0.73 x 0.53 mm and 0.84 and 0.83 mm off the centre line, within 0.01 mm of the datasheet.
- Pin 3 (GND) is a ring, 1.025 mm inside and 1.625 mm outside, round the 0.325 mm sound port. The port is centred
  across the 2.65 mm width and 1.04 mm from the end the ring is at.
- The origin is EasyEDA's, 0.09 mm along the body from its centre, so JLCPCB's placement coordinates match.

Changed here:
- The ring was four loose copper pieces with the same number. It is now one custom pad (a 0.30 mm wide circle, 0.6625
  mm radius).
- The port was a plated hole with no net. It is now a 0.5 mm unplated hole. The port is 0.325 mm, so the board never
  restricts it. 0.5 mm is the ICS-43432's hole this board had.
- Added a courtyard, a body outline on the fab layer, and a silkscreen outline with a pin 1 dot.
- Added a rule area over the body (F.Cu: no copper pour), so the ground pour doesn't leave an island under the can
  between the pads. Pads, tracks and vias are still allowed.

3D model: LCSC has none, so `fmx.3dshapes/MIC-LGA-5_3.5x2.65mm_MSM261DDB019.wrl` is ours, from the datasheet's outline: a
2.65 x 3.50 x 0.30 mm substrate, a 2.35 x 3.20 x 0.68 mm can on it (0.98 mm in all), and a pin 1 mark over pad 1.

`FPC-SMD_10P-P0.50_XUNPU_FPC-05F-10PH15`: JLCPCB / EasyEDA's footprint for J2's socket (XUNPU FPC-05F-10PH15, LCSC
C2856816, 10-pin 0.5 mm, bottom contact, 1.5 mm tall), converted by easyeda2kicad. Its contacts are at the same places
as Optimist's FPC-05F-10PH20 footprint (pin 1 at x = -2.25, pitch 0.5, the same row), so J2 still sits under J3 contact
for contact. Changed: the two mounting tabs (pads 11, 12) are named `MP`, the schematic symbol's pin.

`TestPoint_Pad_D0.8mm`: KiCad's `TestPoint_Pad_D1.0mm` with a 0.8 mm pad (and its silk and courtyard to match), for the
board's test pads. KiCad's library stops at 1.0 mm.

`AUDIO-TH_HC-PJ-313D-B-SMT`: JLCPCB / EasyEDA's footprint for the HC-PJ-313D-B-SMT 3.5 mm jack (LCSC C7501802),
converted by easyeda2kicad. It has six SMD pads (each of the three contacts on two, on opposite sides of the body, 6.75
mm apart) and two 1.3 mm locating holes, as in the datasheet's recommended layout. The plug's opening is at the
footprint's -x end. Changed: the two locating holes are unplated (they were plated holes with no net and no ring), and
the 3D model's path is `${KIPRJMOD}/lib/fmx.3dshapes/`.
