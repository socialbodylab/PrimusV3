# Primus V3 bodypack enclosure

A 3D-printed bodypack for the Primus V3 carrier board, its Feather, and four AA cells.

It is made to slide into a standard mic pouch: a pocket closed on three sides. The LED jacks, the Feather's USB and the outside antenna are all on the top edge, and nothing sticks out at the sides.

This page starts with the two AA versions without a top power socket. Two more, with the **USB power socket on the top edge**, are in [USB power on top](#usb-power-on-top).

The first two versions: the cover and the case differ; the door, clip and USB cover are the same.

| | Antenna inside | Antenna outside, on top |
|---|---|---|
| Editable design (private) | [Primus V3 bodypack, antenna inside](https://claude.ai/artifact/2PkSc6Ex3Km3rBCqAgFRzj) | [Primus V3 bodypack, antenna on top](https://claude.ai/artifact/JBMVMAYN9JjnmmwMWwwdBw) |
| PETG plate | `primus_v3_antenna_inside_P2S-plate-1-petg.3mf` | `primus_v3_antenna_outside_P2S-plate-1-petg.3mf` |
| TPU plate (USB cover) | `primus_v3_antenna_inside_P2S-plate-2-tpu.3mf` | `primus_v3_antenna_outside_P2S-plate-2-tpu.3mf` |
| Cover on its own | `stl/cover_internal.stl` | `stl/cover_external.stl` |
| Case on its own | `stl/case.stl` | `stl/case_external.stl` |

- [`primus_v3_enclosure_drawings.pdf`](primus_v3_enclosure_drawings.pdf): eleven sheets to print on paper, covering all four versions. Each has a full-size sheet with dimensions and an exploded view with a parts list. The two USB versions also have a wiring sheet (4 and 7). Print on Letter at 100% and check the 50 mm bar
- `stl/` and `step/`: each part on its own. STLs are already the right way up for the bed
- `stl/test_*.stl`: small test-fit pieces. **Print these first**, with `usb_cover.stl`, which should snap into `test_jacks`. The three with `slim_socket` or `usb_top` in the name are for the USB versions

Nothing here has been printed yet, and no radio range has been measured. Have someone qualified check the design before it is used, above all the battery wiring.

![Antenna inside](assembled_antenna_inside.png)
![Antenna outside](assembled_antenna_outside.png)
![Battery door open](battery_door_open.png)

## USB power on top

The carrier board stays exactly as it is. Its own USB-C socket (J1) at the bottom is awkward, so both versions below add a second USB-C socket on the top edge and wire it to the **battery plug, J5**. J1 stays as a spare.

| | Slim pack, no batteries | AA pack, USB on top |
|---|---|---|
| Editable design (private) | [Primus V3 slim pack, USB power](https://claude.ai/artifact/EA9p7ykMm52dtwq5MMh5g6) | [Primus V3 AA pack, USB on top](https://claude.ai/artifact/D5w6kefZhmHXycmgZGnKYF) |
| Power | 5 V USB pack that can give 1.5 A or more | 4 AA, or the same kind of USB pack |
| W × H × D (mm) | **64.4 × 73.7 × 21.3** | **64.4 × 73.7 × 37.0** |
| Belt clip | None. It is a pouch pack | Same as before |
| PETG plate, antenna inside | `primus_v3_slim_usb_P2S-plate-1-petg.3mf` (39 g) | `primus_v3_aa_usb_P2S-plate-1-petg.3mf` (55 g plus supports) |
| TPU plate (USB cover and socket pad) | `primus_v3_slim_usb_P2S-plate-2-tpu.3mf` | `primus_v3_aa_usb_P2S-plate-2-tpu.3mf` |
| Back or case on its own | `stl/slim_back.stl` | `stl/case_usb.stl` |
| Cover on its own | `stl/cover_usb.stl` | `stl/cover_usb.stl` |
| For the antenna on top | `stl/slim_back_external.stl` + `stl/cover_external_usb.stl` | `stl/case_external_usb.stl` + `stl/cover_external_usb.stl` |
| Test pieces, print first | `stl/test_slim_socket.stl` + `stl/test_cover_usb_top.stl` + `stl/usb_pad.stl` | `stl/test_usb_top.stl` + `stl/test_cover_usb_top.stl` + `stl/usb_pad.stl` |

The AA pack with USB on top is now the same size as the plain AA pack with the antenna inside, so it can do that pack's job as well.

The door, clip and Feather USB cover are the same as in the first two versions. The covers are not: these have room for the second USB plug. The antenna-on-top backs passed the overlap check in full assemblies, but have not been stress tested.

The socket board lies flat in a pocket behind the main board. A soft printed pad (`usb_pad`) pegs into its two holes, presses it in place and keeps its metal off the main board. It needs no screws.

![Slim pack](assembled_slim_usb.png)
![AA pack, USB on top](assembled_aa_usb.png)

### Why not a right-angle cable into J1

They exist, but none found fits well inside the pack.

| Option | Price | Fit |
|---|---|---|
| [DataPro 1678R](https://www.datapro.net/products/panel-mount-usb-c-extension-cable-right-angle.html), right-angle plug to panel socket, 6 in or 1 ft | $20.45 / $20.95 | Best cable found. Rated for up to 100 W. The plug's body hangs about 18 mm below J1 (judged from the photo) and the cable is stiff |
| [USBFever](https://www.usbfever.com/superp-short-panel-mount-usb-c-female-to-usb-male-jumper-extender-cable), 0.3 m, choice of angled plugs | $7.99 | Same problem, and fewer facts given |
| [Adafruit 6153](https://www.adafruit.com/product/6153), round socket on wires | $2.95 | No plug at J1, but it needs a 14 mm nut and 16.5 mm of depth |
| [Adafruit 4090](https://www.adafruit.com/product/4090), small socket board | $2.95 | 20.3 × 14 × 5 mm. Used in the first design. It needed a housing on top of the AA pack and made both packs bigger |
| **[Adafruit 6050](https://www.adafruit.com/product/6050), sunken socket board (chosen)** | $2.95 | 20.4 × 14.7 × 3.3 mm. The socket sits down in the board, so it fits behind the main board |

A cable from J1 to the top would have to pass the battery holder, where only 2.6 mm is free at the side. J1 also needs a full USB-C cable with its CC wires, which few short extensions state. Two plain wires to J5 avoid both problems.

### What feeding J5 changes

- J5 takes 2 to 16 V, so 5 V from USB suits it. This was read from the circuit, not measured.
- **The slide switch now also turns off USB power** from the top socket. It still does not turn off J1.
- The socket board has the two 5.1 kΩ resistors that ask a USB-C charger for 5 V. It never asks for more than 5 V.
- Keep the total load to about 1.5 A. The socket board is described for 1.5 A, and J5's plug is rated for 2 A.
- The fuse guards against a short, not against a small overload. A resettable fuse may take about twice its rating to trip, which is more than the socket board and plug are meant to carry. Have someone qualified confirm its size.
- Many power banks shut off at low current. Pick one with an always-on or low-current mode.

### Wiring

**Slim pack:** VBUS, through a 2 A resettable fuse, to J5 pin 1 (+). GND to pin 2.

**AA pack:** two Schottky diodes keep the batteries and USB apart.

```
AA +    -- 2.5 A fuse --|>|--+
                             +-- J5 pin 1 (+)
USB VBUS ---------------|>|--+

AA -  and  USB GND ------------- J5 pin 2
```

- **Do not leave the diodes out.** Without them, USB would push current into the AA cells, which can make them leak or burst.
- Use [SB240](https://www.digikey.com/en/products/detail/smc-diode-solutions/SB240/6022609), 2 A 40 V, DO-15. It loses about 0.5 V at 2 A, so the cells run flat a little sooner.
- The stripe on each diode points to J5. They are also meant to protect the board if the pack is wired backward.
- With both connected, the higher voltage carries the load. That is fresh AAs at first, so take them out if you want to use only the USB pack.
- Check polarity at the plug with a meter before it goes into J5. Some ready-made JST leads have the colours swapped. Seen from the front, pin 1 (+) is on the left.

**Route.** Sheets 4 and 7 of the [drawings](primus_v3_enclosure_drawings.pdf) show it.

1. Trim three of the Feather's header pins, behind the main board, to 1.5 mm or less and cover them with polyimide tape. They are the top three in the row nearest the middle, right behind the socket board.
2. Solder red to VBUS and black to GND on the socket board. Seen from the front, GND is the hole at the right end and VBUS is next to it.
3. Lay the socket board in its pocket and the pad over it. Lead both wires past the pad's right side.
4. Run them straight down behind the main board, then turn right near the bottom. In the slim pack, stay between two ribs until the ribs get lower.
5. **Slim pack:** pass red under black and up to the fuse, which lies flat in its own pocket at the right, legs down. Both leads then go down to the open corner at the bottom right.
   **AA pack:** the fuse, diodes and joints go in that corner.
6. The plug goes up into J5 from the corner. Leave the slack there.

| Room for the wires, in the 3D model | Slim pack | AA pack |
|---|---|---|
| Behind the board | 4.1 mm between ribs | 2.6 mm |
| 1.5 mm wire along the whole route | Touches nothing | Touches nothing |
| Wire to the board's solder points | 0.5 mm or more | 0.5 mm or more |
| Fuse, up to 13 × 9 × 3.5 mm | Fits in its pocket | Fits in the corner, with both diodes |

The solder points were taken as 1.6 mm tall, so trim any that stand higher. In the AA pack the diodes and the fuse are too thick to go behind the board. The model has no header pin ends, L1 or J3, so check behind the board by eye before closing it. The bends of real wire and the bulk of the joints were not modelled.

### Checks on these two

| Check | Result |
|---|---|
| Overlaps, slim pack, with the plug sliding in and out | None, apart from the imported board's own |
| Overlaps, AA pack, door locked | None, apart from the imported board's own |
| Opening for the USB plug | 13 × 7 mm, for a plug body up to 12.4 × 6.5 mm |
| Supports | None for the slim back. The AA case needs the same ones as before |

| Stress estimate | Slim pack | AA pack |
|---|---|---|
| 100 N leaning on the back, spread over it | Estimated pass, factor 6.9 against 2 | |
| 100 N push on the plug | Estimated pass, factor 3.0 | Estimated pass, factor 3.6 |
| 30 N cable pull at the top socket, sideways | Estimated pass, factor 2.25 | Estimated pass, factor 3.1 |
| 30 N cable pull, forward | Estimated pass, factor 2.25 | Estimated pass, factor 2.25 |
| 30 N cable pull, backward | Estimated pass, factor 2.2 | Estimated pass, factor 24, **only with the battery holder in place** |
| Door, latch and clip | | Same results as in [Checks](#checks) |

The target is a factor of 2 in every row. **Tape the battery holder in before using the AA pack's top socket.** Without it, the wall behind the socket fails the backward pull (factor about 0.5).

The pull tests are on the printed case and cover only. The socket on its little board, its solder and the soft pad were not tested. A poor print could break at well under these loads.

### Extra parts

| Qty | Slim pack | AA pack, USB on top |
|---|---|---|
| USB-C socket board, Adafruit 6050 | 1 | 1 |
| M2 socket head cover screws | 4 × M2 × 16 | 4 × M2 × 14 |
| M2 heat-set inserts, 3.5 outside × 3 long | 4 | 4 |
| M2 washer, 5 mm outside × 0.3 mm, only with the antenna on top | 1 | 1 |
| Polyimide tape | a little | a little |
| SB240 diode | | 2 |
| Resettable fuse, 16 V | 2 A hold | 2.5 A hold |
| JST PHR-2 plug with 24 AWG leads | 1 | 1 |

The slim pack also needs the antenna, and short Feather sockets and pins from [Parts to buy](#parts-to-buy), but no holder, rod or M3 parts.

## Size

These figures are for the first AA versions.

| | W × H × D (mm) | Cells |
|---|---|---|
| **This pack** | **64.4 × 73.7 × 37.0** (45.5 deep with the clip) | 4 AA |
| Shure ULXD1 | 66 × 86 × 23 | 2 AA |
| Sennheiser SK 100 G4 | about 64 × 82 × 24 | 2 AA |

Width matches a mic pack and height is 8 to 12 mm shorter. **Depth misses the target by 13 to 14 mm.** That comes from the stack: 14.0 mm for the board, Feather and cover, about 4 mm for solder tails and the deck, 16 mm for the holder, and 3 mm for the gap and door. The USB cover adds 1.8 mm at the top. The [slim pack](#usb-power-on-top), at 21.3 mm, is thinner than both mic packs, but its USB power bank has to go somewhere else.

The outside version has a horn for the antenna on its top left corner (seen from the front). It is 14.3 mm tall, so that pack is 88 mm tall, or about 119 mm with the antenna. Width and depth stay the same.

Weight is about 180 g with alkaline cells and before the board, which was not weighed.

| Arrangement | W × H × D (mm) |
|---|---|
| **Flat 4-cell holder behind the board, cells horizontal (chosen)** | 64.4 × 73.7 × 37.0 |
| Same holder, not turned | about 67.4 × 71 × 37 |
| 2 × 2 block behind the board | about 64 × 74 × 52 |
| Flat holder below the board | about 64.4 × 139 × 21 |
| 2 × 2 block below the board | about 64.4 × 105 × 36 |

Only "below the board" gets the depth under 24 mm, and it makes the pack 139 mm tall. Loose contacts in place of a holder would save about 1.5 to 3 mm of depth. They might save some height or width too, which was not worked out.

## In a mic pouch

- **Try the size first.** The AA packs are 13 to 14 mm deeper than a normal mic pack, so a tight or non-stretch pouch may not take it.
- Leave the belt clip off. It adds 8.5 mm of depth, and it is held by two screws.
- The battery switch and the carrier's USB port are at the bottom, so switch the pack on before it goes in. Changing cells also means taking it out.
- The pouch covers the side vents. Check how warm the pack gets inside it.
- The inside antenna faces the front of the pouch. Fabric should matter little, but metal thread or foil lining would block it.

## Battery door

| Option | For | Against |
|---|---|---|
| Velcro strap only | Simple | Loosens when stretched or damp, does not locate the door, cells can shift |
| Sliding door with a detent | Flat | Comes right off and gets lost; the detent alone holds it |
| Hinged door with a snap latch | Quick, captive | The latch carries the battery load and gets tired |
| Snap cover on a tether | Easy to print | The snaps carry the load, and the tether is fiddly |
| **Hinged door that slides 2.6 mm to lock (chosen)** | Captive; five tabs and a steel rod carry the load | More detail to print |

To open: squeeze both orange pads, slide the door down 2.6 mm, and swing it. Two hands or a thumb and finger work. The belt clip is on the door, so the clip can stay on the belt while the case swings down. The pack's own weight pulls the door toward locked. The four slots in the door take a 20 mm hook-and-loop strap, as a backup or to hold a power bank.

## Antenna

The [Feather 6303](https://www.adafruit.com/product/6303) has a **W.FL** connector (also sold as MHF3) on the side that faces the green board. The far more common U.FL, MHF1 and MHF4 plugs do not fit it. Prices and stock are from DigiKey, read on 24 December 2026.

| Version | Part | DigiKey number | Price | Stock | Notes |
|---|---|---|---|---|---|
| **Inside** | KYOCERA AVX 9000352F0-AE20L0100 | 478-9000352F0-AE20L0100-ND | $4.58 | 1,867 | 31 × 30.5 × 0.16 mm sticker, 100 mm cable, plugs straight in. Adafruit suggests it for this Feather |
| Inside, other choice | Inventek B24P-W | | $7.09 | 0 | 102 mm cable. Due about June 2027 |
| **Outside, socket** | Adafruit 5444, W.FL to RP-SMA | 1528-5444-ND | $2.95 | 910 | 200 mm cable, 11 mm thread |
| **Outside, antenna** | Microchip RN-SMA-S-RP, straight | 740-1039-ND | $6.95 | 1,130 | 28.4 mm long. The horn is drawn round this one |
| Outside, not suitable | Taoglas GW.26.0152, right angle | 931-1064-ND | $10.30 | 1,347 | Chosen earlier for the side socket. On top it would point sideways |

**Try the inside one first.** It has nothing to snag or lose, and the pack stays 14 mm shorter. Move to the outside version if range is poor.

Test it on a dancer, with four cells in, at the far end of the stage and facing away. These points could spoil the range:

- The inside antenna is made to sit on metal with 5 mm of it past the edge. Here it sits on plastic, about 11 mm in front of the board, so its datasheet figures do not carry over.
- It lists 3.2 dBi peak gain. The radio module's approval covers up to 2.33 dBi. The RN-SMA-S-RP lists 0.56 dBi. This matters if the pack is ever sold or needs radio approval.
- A body absorbs 2.4 GHz. The inside antenna sits on the side away from the wearer. The outside one stands clear of the pouch, but still close to the body.
- Never run the outside version without its antenna screwed on.

**Inside version.** The antenna sticks in a shallow bed behind the PRIMUS label. Put the cable end toward the outer side wall. The cable leaves the Feather at its lower end, between the two header rows.

**Outside version.** The socket lies in a channel in the back of the horn, with its six-sided part in a pocket so that it should not turn as its nut is tightened. A tab on the case closes the channel. So this version needs its own case as well as its own cover. The horn is on the left because the jack plugs and the Feather's USB fill the rest of the top edge. The cable runs past the inside of the screw post, and the spare coils beside the Feather. Keep the four cover screws tight: the top left one holds the horn steady. That screw needs a thin M2 washer (5 mm outside, 0.3 mm thick) under its head.

## Feather USB cover

A soft plug (TPU 95A) for the port at the top, the same in both versions. Its lid laps 1.5 mm over the wall, and a 0.5 mm bead should snap in behind the wall. Lift it with a fingernail at the notched end, on the jack side. It keeps out dust and splashes at best; it is not a waterproof seal. If it is loose or tight, change `squeeze` or `catch` in `usb_cover`.

The vents in the face are gone as well, to keep more out. The six side vents stay for the power converter. **Check how warm the pack gets on the first long run at full brightness.** These gaps also remain: the slots round the three button keys, the battery switch, the carrier's USB port, and the reset and LED holes.

## Checks

| Check | Result |
|---|---|
| Overlaps with everything in place, door locked | None, apart from the imported board's own |
| Cells to door | 0.30 mm |
| Door to case | 0.20 mm a side |
| Cover to button caps | 0.40 mm |
| Cover to the screen | 0.48 mm |
| Cover to jacks | 0.19 mm |
| Carrier USB-C plug body (12.4 × 7) to opening | 0.5 mm |
| Feather USB-C opening | 13.2 × 7.2 mm, for a plug body up to 12.4 × 6.5 mm |
| USB cover to the Feather | 0.55 mm |
| Inside antenna to the Feather | 2.4 mm |
| Antenna horn to the USB cover | 0.4 mm |
| Outside version's cover to the Feather board | 0.22 mm |
| C12 as ordered (8 × 10.5 mm) to cover | 0.61 mm |
| Battery plug to cover / case | 0.65 / 1.96 mm |
| Case floor to solder tails | 0.80 mm at J5, 1.06 mm at the jacks |
| Thinnest case wall | 1.0 mm, at the jack recess |
| Door sliding and swinging | Only the two latch teeth meet the case, on purpose. They have to spring in about 0.9 mm |

Stress estimates, for typical dry PETG at room temperature:

| Test | Result |
|---|---|
| Latch squeezed to its stop, 3.7 N a side | Estimated pass, factor 3.7 against 2 |
| 30 N jolt pulling the door off through the clip | Estimated pass, factor 3.0 against 2; bends 1.85 mm against a limit of 2 |
| 30 N knock near the antenna's tip, from four diagonal directions | Estimated pass on the cover, factors 2.0 to 2.75 against 2, so the worst one only just makes it; moves up to 0.56 mm. A poor print could break at about 24 N |
| 30 N push from the front on the antenna, all taken by the case | **No verdict.** Factor about 2.2 against 2, with a warning that the figure is rough |
| 15 N snag at the clip's tip | **No verdict.** Factor about 2.9, but it bends too far (3.7 mm) for the figure to be reliable, and a poor print could break at about 14 N |

The antenna, its socket and the screws' grip in the plastic were not part of the knock test. It assumes the cover screws are tight.

Not tested: drops, heat, sweat, thousands of latch cycles, and dance use. The latch should take about 3 N a side to release, worked out from the test's stiffness.

## Check with calipers before printing

1. **Feather height: 7.54 mm** from the top of the green board to the underside of the Feather. That is the 5.00 mm socket ([Adafruit 2940](https://www.adafruit.com/product/2940)) plus the 2.54 mm plastic of the matching short pins ([Adafruit 3002](https://www.adafruit.com/product/3002)). Ordinary long pins need trimming, or they will hold the Feather too high. For any other height, set `stack` in the cover.
2. **C12 height.** The ordered part (LCSC C128462, Panasonic EEEFK1V101P) is 8 mm across and up to 10.5 mm tall. It now clears the cover.
3. Holder size with cells in: 63 across the cells, 58 along them, 16 tall. Also which corner the leads leave from.
4. Longest solder tail under the board: it must be under 2.6 mm. Trim the Feather's header pins if not. With USB on top, three of them must be 1.5 mm or less.
5. USB-C cable's plug body: up to 12.4 × 6.5 mm for the ports on top, and 12.4 × 7 mm for the board's own at the bottom. The board's part (HCTL) differs from the one in the STEP (HRO).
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

- J5 pin 1 is **+**, pin 2 is ground. The inside of the battery door says `4x AA + / -` and `NO LITHIUM`. **There is no reverse-polarity protection and no fuse.** Check polarity with a meter, and put a 2.5 A resettable fuse in the red lead. The fuse guards against a short: it may take about twice its rating to trip.
- Four alkaline or NiMH AAs suit the 2 to 16 V converter. NiMH is better under LED load. The JST-PH plug is rated for 2 A.
- Do not use 1.5 V lithium AAs. Fresh, they put about 3.6 V on the battery-sense pin, which is its limit.
- **The slide switch does not turn off USB power.** On a power bank, unplug to switch off.
- **On a power bank, take the AA cells out.** With both connected, the cells may still carry much of the load, so the bank may not save them and could switch itself off. This was read from the circuit, not measured.
- **Firmware loads through the Feather's own USB-C**, at the top beside the jacks. The carrier's USB-C at the bottom has no data connection to the Feather. The soft USB cover plugs the top port in use.
- About 0.6 mA still flows from the cells when switched off, so take them out for storage.
- Many power banks shut off at low current. Pick one with an always-on or low-current mode.
- The board senses battery voltage on A5, while current firmware reads A4. This board needs its own firmware profile before the battery reading is right.
- There is no cable exit for J3.
- C12 as ordered is too big for its footprint: its 8.3 mm base would overlap C4 (by about 0.4 mm) and just touch C6. Fix that on the board, not in the case.

## Printing (Bambu Lab P2S)

The P2S prints 256 × 256 × 256 mm, so all parts fit on one plate. Use **PETG**. Choose ASA for a hot car or hot stage lights. Avoid PLA: it creeps, and it can soften in a warm car.

| Part | On the bed | Walls / infill | Supports |
|---|---|---|---|
| Case | Front rim | 4 / 30% | Yes, 2.6 mm tall, from the build plate only |
| Case, USB on top | Front rim | **6 / 100%** | Same as the case |
| Slim back | Outside | **6 / 100%** | No |
| Cover, USB on top | Face | **6 / 100%** | No |
| Cover, antenna inside | Face | 4 / 30% | No |
| Cover, antenna on top | Face | **6 / 100%**, for the horn's strength | No |
| USB cover | Lid | Solid TPU 95A | No |
| Socket pad | Flat side | Solid TPU 95A | No |
| Battery door | Outside | 4 / 60% | No. Keep it flat so the springs do not split along the layers |
| Belt clip | Side | 5 / 60% | No. Add a brim |

0.4 mm nozzle, 0.2 mm layers, dry filament. The four PETG parts need about 53 g, or 59 g with the antenna on top, plus supports. The TPU parts need about 1 g or less, on their own plate.

## Parts to buy

| Qty | Item |
|---|---|
| 1 | Flat 4 × AA holder with leads, 58 × 63 × 16 mm (Pololu 1153) |
| 1 | Antenna parts for your version, from the table above |
| 1 | Short sockets (Adafruit 2940) and short pins (Adafruit 3002) |
| 1 | JST PHR-2 plug with 24 AWG leads |
| 1 | Resettable fuse, 2.5 A hold, 16 V, and heat-shrink |
| 4 | M2 × 14 socket head screws (the slim pack needs M2 × 16) |
| 1 | M2 washer, 5 mm outside × 0.3 mm thick, only for the antenna on top |
| 4 | M2 heat-set inserts, 3.5 outside × 3 long |
| 2 | M3 × 6 countersunk screws |
| 2 | M3 heat-set inserts, 5 outside × 4 long |
| 1 | 2 mm steel rod, 64 mm |
| 1 | Thin double-sided tape, under 0.4 mm |
| | Optional: 3 mm light pipe, 2.5 mm cable ties, 20 mm hook-and-loop strap |

The board's own holes are 2.2 mm, which is why the cover uses M2.

## Sources

- [Feather 6303](https://www.adafruit.com/product/6303), [2940 short sockets](https://www.adafruit.com/product/2940), [3002 short pins](https://www.adafruit.com/product/3002), [5444 antenna socket](https://www.adafruit.com/product/5444)
- [ESP32-S3-MINI-1U datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-s3-mini-1_mini-1u_datasheet_en.pdf)
- KYOCERA AVX 9000352F0: [DigiKey](https://www.digikey.com/en/products/detail/kyocera-avx/9000352F0-AE20L0100/21442793), [datasheet](https://datasheets.kyocera-avx.com/9000352F0.pdf)
- Adafruit 5444: [DigiKey](https://www.digikey.com/en/products/detail/adafruit-industries-llc/5444/16584003)
- Taoglas GW.26.0152, not used now: [DigiKey](https://www.digikey.com/en/products/result?keywords=GW.26.0152), [datasheet](https://cdn.taoglas.com/datasheets/GW.26.0152.pdf)
- Microchip RN-SMA-S-RP: [DigiKey](https://www.digikey.com/en/products/result?keywords=RN-SMA-S-RP)
- Inventek B24P-W: [DigiKey](https://www.digikey.com/en/products/result?keywords=B24P-W)
- [Shure ULX-D manual](https://www.manualslib.com/manual/626569/Shure-Ulx-D.html?page=7)
- [Sennheiser SK 100 G4 specification](https://www.sennheiser.com/globalassets/digizuite/41513-en-sp_1119_v2.0_sk_100_g4_product_specification_en.pdf)
- [Pololu 1153 holder](https://www.pololu.com/product/1153)
- [Bambu Lab P2S FAQ](https://wiki.bambulab.com/en/p2s/manual/p2s-faq)
- [TI TPS63070](https://www.ti.com/product/TPS63070)
- [HUSB238 settings](https://done.land/components/power/powersupplies/usb/usbtriggers/husb238/)
- [Heat-set insert holes](https://medesignlab.me.wisc.edu/?p=162)
- [C12, LCSC C128462](https://www.lcsc.com/product-detail/C128462.html) and [a sibling part listing 10.5 mm maximum height](https://www.lcsc.com/product-detail/C401726.html)
- [Adafruit 6050 board files](https://github.com/adafruit/Adafruit-Sunken-USB-Type-C-Breakout-PCB), used for its size, holes and resistors
- [JST-PH rating](https://www.lcsc.com/product-detail/C173752.html)
