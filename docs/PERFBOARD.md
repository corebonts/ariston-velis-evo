# Example Perfboard Layout & Printed Box

Reference build for a 40 × 60 mm (14 × 20 hole) perfboard, 30-pin ESP32-WROOM-32 DevKit, and `LM2596 HW-411` buck converter. The layout was verified against the schematic in [WIRING.md](WIRING.md), and a board built from it works with the heater. That board differs only in its connectors: 8-pin ESP32 sockets in rows 8–15, which cover every pin in use, and jumper wires on J1 instead of a JST-XH plug. Part sizes in the enclosure are typical values — check the dimensions against your own parts before printing.

## Board: 14 × 20 holes, 40 × 60 mm

![Perfboard layout, component side](images/perfboard-layout.svg)

The ESP32 plugs into two 1×15 female headers (2.54 mm pitch, 8.5 mm tall) soldered in A1–A15 and K1–K15. The top of the USB-C port then sits about 17.4 mm above the underside of the perfboard.

| Part | Holes | Connects |
|---|---|---|
| ESP32 left socket (`EN`…`VIN`) | A1–A15 | `GND` = A14, `VIN` = A15 |
| ESP32 right socket (`D23`…`3V3`) | K1–K15 | `TX2` = K9, `RX2` = K10, `GND` = K14 |
| R1 10 kΩ | M10–M13 | `RX2` to heater `TX` |
| R2 20 kΩ | N10–N13 | `RX2` to `GND` |
| R3 10 kΩ | M9–M6 | `TX2` to Q1 base |
| R4 10 kΩ | N6–N9 | Q1 base to `GND` |
| R5 10 kΩ | M4–M1 | Q1 collector to `+5V` pull-up |
| Q1 2N2222A | L5 = C, M5 = B, N5 = E | Flat face toward row 1 |
| J1 JST-XH 5-pin | M16–M20 | `TX`, `RX`, `+5V`, `GND`, `+12V` |

**Bare links:** M4–L4–L5 · M5–M6–N6 · K9–L9–M9 · K10–L10–M10–N10 · M13–M16 · N13–N19–M19

**Insulated wires:** N5–N9–N13 (`GND`) · K14–M19 (`GND`) · L5–M17 (heater `RX`) · M18–M1 (`+5V`)

Run K14–M19 along column L. Don't take the shorter K14–N14 route: it crosses the bare M13–M16 link, and the insulation can melt while soldering.

**LM2596:** M20 → `IN+` · M19 → `IN-` · `OUT+` → A15 · `OUT-` → A14

Before connecting the heater:
1. With nothing powered, check for no continuity between J1 pins 3, 4 and 5, and between A15 and A14.
2. Set the LM2596 to `5.00 V` with `OUT+` disconnected from A15.
3. Leave J1 pin 5 (`+12V`) open until `CN1` pin 6 has passed its load test. Then connect it through the inline fuse described in [WIRING.md](WIRING.md).
4. Never connect USB and the LM2596 output at the same time.

![Built board on the printed sled, with the LM2596 mounted above the ESP32](images/bridge-assembled.jpg)

*The built board on the printed sled, with the LM2596 above the ESP32. The ribbon is held by the clamp on the left.*

## Box

Three printed parts. Print in PETG (or ABS/ASA), not PLA.

| Part | Size as modelled |
|---|---|
| [Hood](../hardware/velis-box-hood.stl) | 65.9 × 49.6 × 50.0 mm |
| [Sled](../hardware/velis-box-sled.stl) | 62.2 × 45.9 × 47.8 mm |
| [Cable clamp](../hardware/velis-box-clamp.stl) | 16.8 × 6.0 × 4.5 mm |

- **Mounting:** tape the box to the heater's inner wall, not to the removable cover.
- **Cable:** the ribbon leaves at the bottom, held by the clamp and two small self-tapping screws.

![Closed box installed inside the lower cover of the heater](images/bridge-installed.jpg)

*Installed in the heater. Unplug the heater before opening it, and secure the ribbon away from the mains wiring and terminals. The small red cover on the ribbon is not included in this repository.*

Check before printing:
- [ ] The perfboard is 40 × 60 mm and the LM2596 is no larger than 21.5 × 44 × 14 mm.
- [ ] The sockets are no taller than 8.5 mm.
- [ ] The ESP32 pin rows are 10 holes apart (25.4 mm).
