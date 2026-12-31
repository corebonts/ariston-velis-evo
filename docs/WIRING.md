# Wiring & Disassembly Guide — Ariston Velis Evo 80 (`HMI-VEL` `000303006801`)

## 1. Disassembly Notes (Reaching the `HMI-VEL` Board)

Always **unplug the heater from 230 V AC mains and wait ≥ 5 minutes** for the primary SMPS capacitor on `TFE-RL` to discharge before opening the housing.

1. Remove the lower plastic cover screws and detach the cover.
2. The first PCB visible is the **Power / Relay board (`TFE-RL`, `000303005800`)** — **do not** use the unpopulated `CN6` next to its bottom relay.
3. Unscrew the corner Phillips screws holding `TFE-RL` and gently move/unseat it out of the way (photograph connectors first if unplugging).
4. Behind the black front LED bezel, remove any retention screws on the HMI bracket (if present), gently flex the **plastic side locking tabs** off their locating pins with a small flathead screwdriver, and push the display assembly gently outward to access the `HMI-VEL` board (`000303006801`). *(Go gently — the plastic tabs are brittle.)*

---

## 2. Verified `CN2` & `CN1` Reference (`HMI-VEL` `15010138_04`)

![HMI-VEL CN2 Close-up](images/hmi-vel-cn2-closeup.jpg)

Looking at the **front** of `HMI-VEL` (`IC1` / `IC3` / buttons side) with `CN3` (NTC) on the left and `CN1` (7-pin, 7 blue wires) on the right, **`CN2`** is counted **1 → 6 from LEFT to RIGHT** (silkscreen `1` on the left). The 6 round test pads on the **back** follow the **exact same 1 → 6 left-to-right order** when `CN3` is left and `CN1` is right.

| `CN2` Pin | Signal | PCB Trace | Measured (vs Pin 4 `GND`) | Connects To |
|---|---|---|---|---|
| **1** (`1`) | **Heater `TX`** | Via `R5` (~730 Ω) → `IC1` Pin 36 (`UART1_TX`) | `4.7 V` idle | `10 kΩ / 20 kΩ` divider → ESP32 `GPIO16` (`RX2`) |
| **2** | **Heater `RX`** | Via `R4` (~730 Ω) → `IC1` Pin 37 (`UART1_RX`) | `4.7 V` idle | `2N2222A` Collector (`C`) + `10 kΩ` pull-up to Pin 3 |
| **3** | **`+5V`** | `IC3` (`78L05A`) Pin 1 (`VOUT`) / `C6 (+)` | `5.0 V` | `10 kΩ` pull-up **ONLY** (`100 mA` max — **never power ESP32 here!**) |
| **4** | **`GND`** | Ground pour / `IC3` Pins 2, 3, 6, 7 | `0 V` (`OL` to mains `L`/`N`/`PE`) | Common `GND` (ESP32 `GND` + divider + `2N2222A` Emitter) |
| **5** | `SWD_CLK` | `IC1` Pin 42 (`PTC4`) | — | Unused |
| **6** | `SWD_DIO` | `IC1` Pin 44 (`PTA4`) | — | Unused |

- **`+12 V` rail (permanent power later — test under load first!):** **`CN1` Pin 6** (2nd pin from right on `CN1`) beeps `0 Ω` to `IC3` Pin 8 (`VIN`, top-right next to `C4`) and measures **`11.6 V` DC unloaded** vs `CN2` Pin 4 `GND`. Since this supply likely also drives the 12 V relay coils on `TFE-RL`, verify it stays stable while the heater is actively heating **and** ESP32 Wi-Fi is active before relying on permanent internal power.

- **Where to solder the `+12 V` wire:** the round test pad on the **back** of `HMI-VEL`, circled in red below. It is on the same rail as `CN1` Pin 6. Don't solder to `CN1`'s own contacts, because solder can creep into the connector.

  ![Back of HMI-VEL with the +12 V test pad circled in red and CN2 pad 4 (GND) in yellow](images/hmi-vel-12v-pad.jpg)

  Check the pad before soldering, as other board versions may differ. With the heater unplugged for at least 5 minutes, hold one probe on the pad:

  | Other probe on | Should be |
  |---|---|
  | `CN1` Pin 6 | Beep |
  | `IC3` Pin 8 | Beep |
  | `CN2` Pin 4 (`GND`) | No steady beep |
  | `CN2` Pin 3 (`+5V`) | No steady beep |

  A brief chirp on the last two can just be capacitors charging. If either of the first two doesn't beep, don't use the pad. Solder quickly with thin, flexible wire, fix the wire to the board about 1 cm from the joint so the pad takes no strain, and insulate the joint.

- **Connector pitch & recommended 5-pin JST-XH pigtail:** `CN2` uses **~2.0 mm pitch**, so standard **2.54 mm** JST-XH / Dupont headers will not plug directly onto `CN2`. The cleanest permanent approach is to solder 4 thin wires to `CN2` Pins 1–4 plus 1 wire to the `+12 V` pad above and crimp a single keyed **5-pin JST-XH (2.54 mm)** inline plug mating to the perfboard:
  1. `TX` (`CN2` Pin 1)
  2. `RX` (`CN2` Pin 2)
  3. `+5V` (`CN2` Pin 3 — level shifter pull-up only)
  4. `GND` (`CN2` Pin 4 — natural guard pin between `+5V` and `+12V`)
  5. `+12V` (`+12 V` pad through the inline fuse in section 4, `11.6 V` — feeds `LM2596 IN+`)

---

## 3. Bidirectional 5 V ↔ 3.3 V Level Shifter (1× `2N2222A` + 5 Resistors)

### `2N2222A` TO-92 Pinout
Holding the **flat face toward you** with the 3 legs pointing **down**:
- **Left:** Emitter (`E`)
- **Middle:** Base (`B`)
- **Right:** Collector (`C`)

*(Quick diode-mode check: RED probe on Middle `B` → `B-E` reads ~5–20 mV higher than `B-C`, e.g., `0.71 V` vs `0.70 V`.)*

### Full Schematic (`9600 8N1`, `uart_tx_inverted: "true"`)

```text
COMMON GROUND:
  CN2 Pin 4 (GND) ──────────────────────────────────── ESP32 GND

RX PATH (Heater 4.7 V TX -> ESP32 3.3 V RX2):
  CN2 Pin 1 (TX) ──[ 10 kΩ ]──┬─────────────────────── ESP32 GPIO16 (RX2)
                              │
                          [ 20 kΩ ]   (-> ~3.06 V with onboard R5)
                              │
                             GND

TX PATH (ESP32 3.3 V TX2 -> Heater 4.7 V RX, uart_tx_inverted: "true"):
                                       CN2 Pin 3 (+5V)
                                             │
                                         [ 10 kΩ ]  (or 4.7 kΩ)
                                             │
                                             ├── CN2 Pin 2 (RX)
                                             C (Right)
  ESP32 GPIO17 (TX2) ──[ 10 kΩ ]──┬── B (Mid) [ 2N2222A ]
                                  │          E (Left)
                              [ 10 kΩ ]      │
                                  │          ▼
                                 GND        GND
```

- **Fail-safe on ESP reset / power-off:** Base pull-down keeps `2N2222A` OFF whenever `GPIO17` is high-Z or unpowered, so `CN2` Pin 2 cleanly idles at `+5 V`.
- **ESP32 `GPIO17` never sees `4.7 V`** (fully isolated from the 5 V pull-up by the NPN junction).

---

## 4. ESP32-WROOM-32 Board & Power Options

![ESP32-WROOM-32 DevKit](images/esp32-wroom-32.jpg)

- **UART2 pins (right header):** `RX2` = `GPIO16`, `TX2` = `GPIO17` (leaves USB `UART0` completely free for flashing/logs).
- **Power (Bench Bring-Up):** USB-C from an isolated **USB power bank** (do not connect `VIN` yet).
- **Power (Permanent Install — after Level A & B are verified):**
  1. Connect `LM2596 HW-411` `IN+` / `IN-` to a 12 V source on the bench **without the ESP32 connected**.
  2. Turn the blue potentiometer until `OUT+` measures **exactly `5.00 V` DC** on a multimeter.
  3. Lock the trimpot screw with a drop of glue / nail polish.
  4. Wire the `+12 V` pad (`11.6 V`, through the fuse below and 5-pin JST-XH Pin 5) → `LM2596 IN+`, `CN2` Pin 4 (`GND`) → `LM2596 IN-`, and `LM2596 OUT+` (`5.0 V`) → ESP32 **`VIN`** (bottom-left pin). Optionally add a `100 µF` + `100 nF` decoupling cap across `VIN` / `GND`.
- **`+12 V` fuse:** an inline 5×20 mm holder with a `T315mA` (slow-blow) glass fuse in the `+12 V` wire, as close to the `+12 V` pad as possible so it covers the whole cable run:
  ```text
  +12 V pad ──[ inline holder, T315mA ]── J1 Pin 5 ── LM2596 IN+
  ```
  Cover the solder joints with heat-shrink and tie the holder so it can't touch the heater's boards or terminals. **Not tested:** the heater's `12 V` supply may be too weak to blow this fuse on a short.

---

## 5. 3D-Printed Enclosure Notes

Board layout and printed box: [PERFBOARD.md](PERFBOARD.md).

- **Material:** Print in **PETG** (or ABS/ASA), not PLA — ambient temps inside the heater's lower cover can reach 40–55 °C.
- **Design:** The box has to insulate the perfboard + `LM2596` from metal tank surfaces and 230 V wiring, and keep the ESP32's **PCB Wi-Fi antenna** facing away from the tank.
