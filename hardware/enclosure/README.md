# Primus V3 bodypack enclosure

A 3D-printed bodypack for the Primus V3 carrier board, its Feather, and four AA cells.

- Editable design, exploded view, build steps and stress tests: <https://claude.ai/artifact/2PkSc6Ex3Km3rBCqAgFRzj> (private)
- `primus_v3_enclosure_P2S.3mf`: case, cover, door and clip, laid out with wall, infill and support settings
- `stl/` and `step/`: each part on its own. STLs are already the right way up for the bed
- `stl/test_*.stl`: four small test-fit pieces. **Print these first**

Nothing here has been printed yet. Have someone qualified check the design before it is used, above all the battery wiring.

![Assembled](assembled.png)
![Battery door open](battery_door_open.png)

## Size

| | W × H × D (mm) | Cells |
|---|---|---|
| **This pack** | **64.4 × 73.7 × 36.0** (44.5 deep with the clip) | 4 AA |
| Shure ULXD1 | 66 × 86 × 23 | 2 AA |
| Sennheiser SK 100 G4 | about 64 × 82 × 24 | 2 AA |

Width matches a mic pack and height is 8 to 12 mm shorter. **Depth misses the target by 12 to 13 mm.** That comes from the stack: 13 mm for the board, Feather and cover, about 4 mm for solder tails and the deck, 16 mm for the holder, and 3 mm for the gap and door. Weight is about 181 g with alkaline cells and before the board, which was not weighed.

| Arrangement | W × H × D (mm) |
|---|---|
| **Flat 4-cell holder behind the board, cells horizontal (chosen)** | 64.4 × 73.7 × 36 |
| Same holder, not turned | about 67.4 × 71 × 36 |
| 2 × 2 block behind the board | about 64 × 74 × 51 |
| Flat holder below the board | about 64.4 × 139 × 20.5 |
| 2 × 2 block below the board | about 64.4 × 105 × 35 |

Only "below the board" gets the depth under 24 mm, and it makes the pack 139 mm tall. Loose contacts in place of a holder would save only 1.5 to 3 mm.

## Battery door

| Option | For | Against |
|---|---|---|
| Velcro strap only | Simple | Loosens when stretched or damp, does not locate the door, cells can shift |
| Sliding door with a detent | Flat | Comes right off and gets lost; the detent alone holds it |
| Hinged door with a snap latch | Quick, captive | The latch carries the battery load and gets tired |
| Snap cover on a tether | Easy to print | The snaps carry the load, and the tether is fiddly |
| **Hinged door that slides 2.6 mm to lock (chosen)** | Captive; five tabs and a steel rod carry the load | More detail to print |

To open: squeeze both orange pads, slide the door down 2.6 mm, and swing it. Two hands or a thumb and finger work. The belt clip is on the door, so the clip can stay on the belt while the case swings down. The pack's own weight pulls the door toward locked. The four slots in the door take a 20 mm hook-and-loop strap, as a backup or to hold a power bank.

## Checks

| Check | Result |
|---|---|
| Overlaps with everything in place, door locked | None, apart from the imported board's own |
| Cells to door | 0.30 mm |
| Door to case | 0.20 mm a side |
| Cover to button caps | 0.25 mm |
| Cover to jacks | 0.17 mm |
| Carrier USB-C plug body (12.4 × 7) to opening | 0.5 mm |
| Feather USB-C opening | 13.2 × 7.8 mm, centred on the port, so 0.4 mm round the same plug |
| C12 as ordered (8 × 10.5 mm) to cover | 0.30 mm, under a roof 0.6 mm thick |
| Battery plug to cover / case | 0.65 / 1.96 mm |
| Case floor to solder tails | 0.80 mm at J5, 1.06 mm at the jacks |
| Thinnest case wall | 1.0 mm, at the jack recess |
| Door sliding and swinging | Only the two latch teeth meet the case, on purpose. They have to spring in about 0.9 mm |

Stress estimates, for typical dry PETG at room temperature:

| Test | Result |
|---|---|
| Latch squeezed to its stop, 3.7 N a side | Estimated pass, factor 3.7 against 2 |
| 30 N jolt pulling the door off through the clip | Estimated pass, factor 3.0 against 2; bends 1.85 mm against a limit of 2 |
| 15 N snag at the clip's tip | **No verdict.** Factor about 2.9, but it bends too far (3.7 mm) for the figure to be reliable, and a poor print could break at about 14 N |

Not tested: drops, heat, sweat, thousands of latch cycles, and dance use. The latch should take about 3 N a side to release, worked out from the test's stiffness.

## Check with calipers before printing

1. **Feather height.** Top of the carrier board to the underside of the Feather. The board STEP has 5.93 mm, but ordinary sockets and headers give about 11 mm. For about 11 mm, print `cover_tall` and use M2 × 18 screws; the pack becomes 41.1 mm deep. For anything else, set `stack` in the cover.
2. **C12 height.** The ordered part (LCSC C128462, Panasonic EEEFK1V101P) is 8 mm across and 10.2 mm tall, up to 10.5. The STEP shows a smaller 6.3 × 5.8 mm part. The cover has a hollow for the tall one. If C12 changes, set `c12_height` in the cover. With `cover_tall` there is plenty of room.
3. Holder size with cells in: 63 across the cells, 58 along them, 16 tall. Also which corner the leads leave from.
4. Longest solder tail under the board: it must be under 2.6 mm. Trim the Feather's header pins if not.
5. USB-C cable's plug body: up to 12.4 × 7 mm fits both ports. The board's part (HCTL) differs from the one in the STEP (HRO).
6. Jack plug bodies: the jacks are 12.2 mm apart, so up to about 11 mm wide.
7. Battery plug in J5: it should stick out no more than about 4 mm.
8. Heat-set inserts: 3.5 mm outside for M2, 5.0 mm for M3.
9. Belt thickness: up to 5 mm.

The Feather's pin columns look swapped in the PCB to suit a screen-up Feather with its USB at the jack edge. Check that against a real Feather before soldering.

## Where the numbers come from

- **Measured from the board's STEP and KiCad files** (branch `controller-hardware`, read only): board outline, holes, jacks, USB, switch, J5, screen, buttons, LED, tail lengths. The STEP is older than the last PCB edit, lacks L1, J3 and the Feather headers, and shows the wrong C12.
- **Looked up:** mic pack sizes, holder size, printer volume, chip ratings, insert hole rule (outside diameter less 0.3 mm).
- **Assumed:** everything in the caliper list, the screen's visible area (about 15 × 25 mm), switch travel (2 mm), and which way the switch is on.

## Power findings

- J5 pin 1 is **+**, pin 2 is ground. The inside of the battery door says `4x AA + / -` and `NO LITHIUM`. **There is no reverse-polarity protection and no fuse.** Check polarity with a meter, and put a 2.5 A resettable fuse in the red lead.
- Four alkaline or NiMH AAs suit the 2 to 16 V converter. NiMH is better under LED load. The JST-PH plug is rated for 2 A.
- Do not use 1.5 V lithium AAs. Fresh, they put about 3.6 V on the battery-sense pin, which is its limit.
- **The slide switch does not turn off USB power.** On a power bank, unplug to switch off.
- **On a power bank, take the AA cells out.** With both connected, the cells may still carry much of the load, so the bank may not save them and could switch itself off. This was read from the circuit, not measured.
- **Firmware loads through the Feather's own USB-C**, at the top beside the jacks. The carrier's USB-C at the bottom has no data connection to the Feather. A dust plug can cover the top port in use.
- About 0.6 mA still flows from the cells when switched off, so take them out for storage.
- Many power banks shut off at low current. Pick one with an always-on or low-current mode.
- The board senses battery voltage on A5, while current firmware reads A4. This board needs its own firmware profile before the battery reading is right.
- There is no cable exit for J3.
- C12 as ordered is too big for its footprint: its 8.3 mm base would overlap C4 (by about 0.4 mm) and just touch C6. Fix that on the board, not in the case.
- There is copper on both layers under the Feather's antenna. The case keeps metal away from that end: the nearest screw is about 8 mm off and the cells about 11 mm behind.

## Printing (Bambu Lab P2S)

The P2S prints 256 × 256 × 256 mm, so all parts fit on one plate. Use **PETG**. Choose ASA for a hot car or hot stage lights. Avoid PLA: it creeps, and it can soften in a warm car.

| Part | On the bed | Walls / infill | Supports |
|---|---|---|---|
| Case | Front rim | 4 / 30% | Yes, 2.6 mm tall, from the build plate only |
| Cover | Face | 4 / 30% | No |
| Battery door | Outside | 4 / 60% | No. Keep it flat so the springs do not split along the layers |
| Belt clip | Side | 5 / 60% | No. Add a brim |

0.4 mm nozzle, 0.2 mm layers, dry filament. The four parts need about 53 g, plus supports.

## Parts to buy

| Qty | Item |
|---|---|
| 1 | Flat 4 × AA holder with leads, 58 × 63 × 16 mm (Pololu 1153) |
| 1 | JST PHR-2 plug with 24 AWG leads |
| 1 | Resettable fuse, 2.5 A hold, 16 V, and heat-shrink |
| 4 | M2 × 14 socket head screws (M2 × 18 for the tall cover) |
| 4 | M2 heat-set inserts, 3.5 outside × 3 long |
| 2 | M3 × 6 countersunk screws |
| 2 | M3 heat-set inserts, 5 outside × 4 long |
| 1 | 2 mm steel rod, 64 mm |
| 1 | Thin double-sided tape, under 0.4 mm |
| | Optional: USB-C dust plug, 3 mm light pipe, 2.5 mm cable ties, 20 mm hook-and-loop strap |

The board's own holes are 2.2 mm, which is why the cover uses M2.

## Sources

- [Shure ULX-D manual](https://www.manualslib.com/manual/626569/Shure-Ulx-D.html?page=7)
- [Sennheiser SK 100 G4 specification](https://www.sennheiser.com/globalassets/digizuite/41513-en-sp_1119_v2.0_sk_100_g4_product_specification_en.pdf)
- [Pololu 1153 holder](https://www.pololu.com/product/1153)
- [Bambu Lab P2S FAQ](https://wiki.bambulab.com/en/p2s/manual/p2s-faq)
- [TI TPS63070](https://www.ti.com/product/TPS63070)
- [HUSB238 settings](https://done.land/components/power/powersupplies/usb/usbtriggers/husb238/)
- [Heat-set insert holes](https://medesignlab.me.wisc.edu/?p=162)
- [C12, LCSC C128462](https://www.lcsc.com/product-detail/C128462.html) and [a sibling part listing 10.5 mm maximum height](https://www.lcsc.com/product-detail/C401726.html)
- [JST-PH rating](https://www.lcsc.com/product-detail/C173752.html)
