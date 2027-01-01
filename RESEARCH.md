# Ariston Velis Evo 80 — ESP32 / ESPHome Research & Design Notes

## 1. Confirmed Hardware (Inspected Physical PCBs)

- **Model:** Ariston **Velis Evo 80 EU** (standard LED panel, non-Plus, non-Wi-Fi)
- **Front Panel:** Radial blue LED temperature dots (`40°` / `50°` / `60°` / `70°` / `80°`), tactile `+` / `-` buttons, `ECO` button, `Power` button, `READY` shower icon.

![Ariston Velis Evo 80 control panel with the 40 and 50 steps lit](docs/images/control-panel.jpg)

- **Confirmed PCBs (from physical inspection):**
  - **HMI / Display & Control PCB:** Ariston `65116357` — Thermowatt/Bitron **`HMI-VEL`**, sticker **`000303006801`**, `660060124902 - HMI-VEL 06.02.01`, **`SAFETY SW 01.04.10`** (same safety SW version as Velis Evo Plus!), silkscreen **`740190023403 - HMI-VEL`** / **`15010138_04`**.
    - **MCU (`IC1`):** NXP Kinetis **MKE02ZxxVLD4** (44-pin LQFP) with external crystal `QZ1` on Pins 9–10 (`EXTAL`/`XTAL`).
    - **5 V Regulator (`IC3`):** ST **`78L05A`** (SO-8, 100 mA max).
    - **NTC Probes:** Plugged into **`CN4`** and **`CN3`** (3-wire dual-thermistor probes: yellow/brown/red).
    - **Power-Board Harness:** **`CN1`** (7-pin plug, 7 blue wires going to `CN5` on `TFE-RL`; Pin 6 [2nd from right] = `+12V` measured `11.6 V` unloaded).
    - **Service/UART Port:** **`CN2`** (unpopulated 6-pin SMD edge header on front + 6 round test pads on back, located between `CN3` and `CN1`).
    - Reference photos: [HMI Front](docs/images/hmi-vel-front.jpg) · [HMI Back](docs/images/hmi-vel-back.jpg) · [CN2 Close-up](docs/images/hmi-vel-cn2-closeup.jpg)
  - **Main Power / Relay PCB:** Ariston `65116249` — Thermowatt **`TFE-RL`**, sticker **`000303005800`**, 3× `HF152F 012-1HT` 16 A 250 VAC relays, green mains block `CN2`, and yellow ferrite flyback isolation transformer **`9741H130`** in the SMPS. *(Warning: ignore the unpopulated `CN6` near the bottom relay on `TFE-RL` — that is on the HV board.)*
    - Reference photos: [Power Board Full](docs/images/power-board-tfe-rl.jpg) · [Power Board SMPS](docs/images/power-board-tfe-rl-smps.jpg)

---

## 2. Prior Art & Confidence Level

| Reference Project | Target Model | Status |
|---|---|---|
| [`andrei-marinache/ariston-esp32`](https://github.com/andrei-marinache/ariston-esp32) | Velis Evo **Plus** 100 EU (`HMI-VEL-TOP EU`, `000303007003`) | **Confirmed working** (Read + Write, ESPHome via `CN6`) |
| [Elektroda `topic4148462`](https://www.elektroda.com/rtvforum/topic4148462.html) | Velis 80 **Wi-Fi** | **Confirmed** (original UART captures; 2,675 frames verified checksum-valid in `jaspweowaale/ariston-lydos-uart-research`) |
| [`jaspweowaale/ariston-lydos-uart-research`](https://github.com/jaspweowaale/ariston-lydos-uart-research) | Velis / Lydos family | Cross-model protocol verification & electrical safety checklist |
| **Our target:** Velis Evo 80 EU (`HMI-VEL`, `000303006801`, `15010138_04`) | Standard LED Velis Evo 80 | **Read confirmed on `CN2` (2026-12-29)**, see Section 7. **Write confirmed (2026-12-30)** for Power, ECO, Anti-legionella and target steps 50 and 60 |

### Evidence on Whether `CN2` Will Answer (Reviewed 2026-12-29)

- **For:** `ariston-esp32` works on an Evo Plus **without factory Wi-Fi**, on a board with the same 6-pin layout. That board also stays silent until it is polled.
- **Against:** in [Elektroda post #70](https://www.elektroda.com/rtvforum/topic4148462-60.html), a user reports no UART output on an older non-Wi-Fi Ariston, on the pins the Wi-Fi version uses. The post names neither the board nor whether it was polled, so passive listening alone could explain it.
- **Conclusion:** settled on 2026-12-29. `HMI-VEL` answers on `CN2` (Section 7).

---

## 3. Confirmed Hardware Interface (`CN2` on `HMI-VEL` `15010138_04`)

Traced directly from high-resolution front/back PCB photos of `740190023403 - HMI-VEL` (matches the exact 6-pin Thermowatt pinout standard used on `CN6` of `HMI-VEL-TOP EU`, labeled **`CN2`** on this board):

### `CN2` (Unpopulated 6-pin SMD edge header on front / 6 round pads on back)
- **Location:** Bottom edge of front PCB between `CN3` (NTC) and `CN1` (7 blue wires), right next to `IC3` (`78L05A`). Silkscreen **`1`** is on the **left** (closest to `CN3`).
- **Serial parameters:** `9600 baud, 8N1`, **5 V TTL logic** (requires 5 V ↔ 3.3 V level shifter or digital isolator for ESP32).
- **Pinout (counted 1 → 6 from LEFT to RIGHT on both front and back when `CN3` is left and `CN1` is right — verified with multimeter):**
  1. **`TX`** — Traces via series resistor `R5` (~730 Ω in-circuit) to `IC1` Pin 36 (`PTC7 / UART1_TX`); **measured `4.7 V` idle** → **ESP RX** (via voltage divider / level shifter)
  2. **`RX`** — Traces via series resistor `R4` (~730 Ω in-circuit) to `IC1` Pin 37 (`PTC6 / UART1_RX`); **measured `4.7 V` idle** → **ESP TX** (via NPN/MOSFET level shifter)
  3. **`+5V`** — Connected to `C6 (+)` / `C7` / `IC3` (`78L05A`) Pin 1 (`VOUT`); **measured `5.0 V`**. **Level shifter HV reference ONLY (`100 mA` max — DO NOT power an ESP from this pin!)**
  4. **`GND`** — Tied directly to ground pour and `IC3` Pins 2/3/6/7
  5. **`SWD_CLK`** — Traces to `IC1` Pin 42 (`PTC4`) — unused
  6. **`SWD_DIO`** — Traces to `IC1` Pin 44 (`PTA4`) — unused
- **Datasheet check:** the 44-LQFP column of the [NXP KE02 datasheet](https://www.nxp.com/docs/en/data-sheet/MKE02P64M40SF0.pdf) lists the same functions on Pins 36, 37, 42 and 44, and `EXTAL`/`XTAL` on Pins 9–10. Input high is `0.65 × VDD` minimum (`3.25 V` at `5 V`), so a direct 3.3 V ESP TX would have almost no margin.

### Powering the ESP32
- **During prototyping:** Use an **external isolated 5 V USB power bank**. Many switch off at the ESP32's low load; ours did, and it looked like random restarts. A second load on the bank or an isolated two-prong charger avoids this.
- **Permanent install (once confirmed):** `+12V` enters the HMI board on **`CN1` Pin 6 (2nd from right, measured `11.6 V` unloaded)**, feeding `IC3` (`78L05A`) Pin 8 (`VIN`, top-right pin next to `C4`). Because this rail also powers the 12 V relay coils on `TFE-RL`, **measure `CN1` Pin 6 under full load** (heating active + ESP32 Wi-Fi active) before committing to permanent `LM2596 HW-411` internal power.

---

## 4. UART Wire Protocol (`C3` Framing)

Confirmed byte-identical across Velis 80 Wi-Fi and Velis Evo Plus 100 EU:

- **Request (ESP → Heater):** `C3 41 <cmd> <len> <data...> <checksum>`
- **Response (Heater → ESP):** `C3 14 <cmd> <len> <data...> <checksum>` (heater ACKs frames with `0x3C`)
- **Checksum:** `sum(all preceding bytes) & 0xFF`
- **Register encoding:** 16-bit little-endian (`lo hi`, e.g., `0x2D79` is sent as `79 2D`).
- **Behavior on non-Wi-Fi units:** `CN2` (on `HMI-VEL`; `CN6` on Evo Plus) stays silent until polled by the ESP.
- **Commands:**
  - `0x52` — Init handshake: `C3 41 52 03 02 0B 00 66` → `C3 14 52 04 1D FE 00 13 5B`
  - `0x23` — Batch read (up to 6 registers per frame)
  - `0x25` — Single register read: returns 4 single bytes (`[val, min, max, default]`, `len=4`) for 1-byte registers, or 4 × 2-byte LE values (`len=8`) for 2-byte registers
    - *Evidence:* inferred from Elektroda captures of the Wi-Fi model. `44 24` returned `DC 05 C8 00 B8 0B DC 05` (1500 / 200 / 3000 / 1500) and `11 23` returned `00 00 01 00`. `ariston-esp32` describes the reply as a 2-byte value followed by limits. Confirmed on `HMI-VEL`: `05 21`, `06 21`, `0A 21` and `DD 27` return `len=4`; `79 2D` and `60 2D` return `len=8`.
    - `79 2D` and `60 2D` report limits of `-32768` / `32767`, so the heater gives **no usable range**. The firmware's own limits are the only ones.
  - `0x33` — Single register write (`33 <reg_lo> <reg_hi> <value...>`)
- **Known MCU Reset Hazard:** **Never read or scan `0x0000`–`0x0005`.** Reading `0x0000` resets the heater's MCU. Always start any register scan at `0x0010` or above.

### Reference Register Map (Confirmed on Velis Evo Plus / Wi-Fi — Verify on `HMI-VEL`)

| Register (`lo hi`) | Meaning | Format | Level A (Read) | Level B (Write) | Notes for LED Velis Evo (`HMI-VEL`) |
|---|---|---|---|---|---|
| `68 13` / `69 13` | Right tank bottom / top NTC | °C × 10 | Yes | — | Cold inlet tank |
| `6A 13` / `6B 13` | Left tank bottom / top NTC | °C × 10 | Yes | — | Hot outlet tank |
| `60 10` | Average of 4 thermistors | °C × 10 | Yes | — | Heating follows this value, not `6E 9E` (Section 7) |
| `6E 9E` | Panel-displayed temp | °C × 10 | Yes | — | Populated (`48.4 °C` seen); weighted and smoothed (Section 7) |
| `79 2D` | Target (set) temperature | °C × 10 | Yes | Yes (`0x33`) | **Panel steps are stored as `40` / `48` / `58` / `68` / `77 °C`** (Section 7). Level B refuses any other value, anything above `TSAF`, and all writes until `TSAF` is read |
| `60 2D` | Max temperature (`TSAF`) | °C × 10 | Yes | No (read-only) | Factory safety ceiling; `80.0 °C` here |
| `C4 4B` | Heating active | 1 byte | Yes | — | `!= 0` = heating; followed target changes |
| `D3 4B` | Anti-legionella running | 1 byte | Yes | — | — |
| `5E 47` | Minutes to target temp | 1 byte | Yes | — | 5-min steps; read `0` while heating on `HMI-VEL` (Section 7) |
| `05 21` | Power (on/off) | 1 byte | Yes | Yes (`0x33`) | Confirmed: follows the Power button |
| `06 21` | ECO mode | 1 byte | Yes | Yes (`0x33`) | `0x00` / `0x01`; confirmed: follows the ECO button |
| `0A 21` | Anti-legionella setting | 1 byte | Yes | Yes (`0x33`) | `0x00` / `0x01` |
| `DD 27` | Mode / Power state | 1 byte | Yes (raw) | No | Stayed at `1` with power on and off and ECO on and off, so it is **not** a power state here |

---

## 5. Safety Requirements & Design Safeguards

### Hardware / Electrical Safety (Before Probing)
1. **Unplug and wait** several minutes for internal SMPS capacitors to discharge before opening the casing.
2. **Verify low-voltage reference isolation:** With the heater unplugged and discharged, measure resistance/continuity with a CAT II/III multimeter between **`CN2` Pin 4 (`GND`)** (on `HMI-VEL` — **never** the `CN6` pads on HV `TFE-RL`) and Mains `L`, `N`, and `PE`. Note: an `OL` multimeter reading rules out a direct mains-referenced rail (consistent with the visible `9741H130` transformer), but does not constitute a formal mains-rated hi-pot insulation test.
3. **Bench-test with isolation:** Power the ESP32 from an **isolated USB power bank** (or use a USB isolator / battery-powered laptop) when sniffing or testing **`CN2`**.
4. **Keep UART0 free for logs:** On ESP32, avoid UART0 boot-log pins for the heater UART so ROM boot garbage is never transmitted onto the heater bus.

### Thermal & Firmware Safety (Critical Findings)
- **Factory thermal safety stays intact:** The heater's own MCU controls the relays, reads all 4 NTCs, enforces `TSAF`, and sits behind the physical thermal safety cut-out. An ESP crash or Wi-Fi dropout cannot leave a relay stuck on.
- **IMPORTANT — Serial target-temp clamping:** Testing on `ariston-esp32` revealed that **the heater's UART `0x33` write to `79 2D` can accept values outside the front panel's normal range**. Therefore, our ESP firmware **must hard-enforce bounds in C++/ESPHome** before sending any write frame:
  - Only send one of the five values the LED panel stores: `40` / `48` / `58` / `68` / `77 °C`. Refuse everything else instead of rounding it.
  - Read `60 2D` (`TSAF`) and never allow writes above `min(80 °C, TSAF)`.
- **Safe boot defaults:** Set `restore_mode: DISABLED` and `optimistic: false` on all switches/numbers so an ESP restart **never** powers off the heater or alters setpoints. Always update HA state from a read-back (`0x25`), never optimistically.
- **Two-stage rollout:**
  - **Level A firmware:** Compiles *without* any `0x33` write actions — only sends `0x52` init + `0x23`/`0x25` reads.
  - **Level B firmware:** Adds bounded `0x33` write actions (Power, ECO, clamped Target Temp) after Level A telemetry is proven stable.

---

## 6. Software Stack Recommendation

- **Recommended:** **ESPHome** (native Home Assistant API)
  - Simplest, most reliable HA integration (auto-discovery, OTA updates, safe-mode rollback, live remote UART hex logs for debugging without taking the cover back off).
  - Can also enable ESPHome's built-in `mqtt:` component later if you ever prefer MQTT over native API.

---

## 7. First Level A Verification & Troubleshooting `CN2`

### Results on `HMI-VEL` `000303006801` (2026-12-29)
Powered by an isolated wall charger, `12 V` wire disconnected, about ten minutes in total. All four criteria below passed.

- **Handshake:** `C3 41 52 03 02 0B 00 66` → `3C C3 14 52 04 1D FE 00 13 5B`. Every reply starts with the `3C` acknowledgement.
- **Latency:** roughly 20–110 ms by log timestamps.
- **Temperatures:** right tank 58.3 / 59.0 °C, left tank 48.3 / 48.1 °C (bottom / top). The reported average, 53.4 °C, equals the mean of the four.
- **Buttons:** ECO on/off changed `06 21`, Power off/on changed `05 21`. `DD 27` did not change.
- **Heating flag:** went off when the target dropped below the water temperature, and on again when it was raised.
- **Target (`79 2D`) by panel step:**

  | Panel | 40 | 50 | 60 | 70 | 80 |
  |---|---|---|---|---|---|
  | Stored | 40.0 | 48.0 | 58.0 | 68.0 | 77.0 |

  Step 60 was confirmed directly on the panel; the others are matched by order.

### Level B Write Results (2026-12-30)
Eight writes, one from a test script and seven from Home Assistant. Each was confirmed by a `0x25` read-back and matched the front panel.

- **Reply to a write:** a bare `3C`, with no `C3 14 33` frame. The read-back is therefore the only proof that a value was stored.
- **ECO (`06 21`):** on and off, e.g. `C3 41 33 03 06 21 01 62`. The target did not change with ECO on.
- **Power (`05 21`):** off and on. The target was kept.
- **Anti-legionella (`0A 21`):** off and on.
- **Target (`79 2D`):** step 60 (`C3 41 33 04 79 2D 44 02 27`) and step 50 (`C3 41 33 04 79 2D E0 01 C2`).
- **Run time:** after 1.5 hours of running, the ESP32 and the DC-DC converter remained cool to the touch (no temperature measured).

**Not tested:** writing target steps 40, 70 and 80, whether a written target starts heating (60 was set for only 19 seconds), stability beyond a few hours, the anti-legionella cycle, and the `12 V` supply voltage under full load.

### Time to Target Reads Zero (2026-12-31)
"Time to Target Temperature" (`5E 47`) read `0` throughout two captures (10:44–10:52 and 11:00–11:06) on the installed unit, although the heating flag was on and the water was below the `48 °C` target (panel-shown `38.9–42.8 °C`).

- **Reply:** all 12 logged `D3 4B … CC 4B` replies carried `00 01 00 00 00 04 00`. No byte counted down.
- **Decoding:** we read the fourth byte, `d[3]`, as [`ariston-esp32`](https://github.com/andrei-marinache/ariston-esp32) does on an Evo Plus 100. Its author reports on [Elektroda](https://www.elektroda.com/rtvforum/topic4148462-60.html) (about 700 frames) that this byte ranged from `0` to `105` minutes.
- **Cause:** unknown. It may be a model or firmware difference, or a condition not met during these captures.
- **Decision:** keep the sensor, and check its Home Assistant history for non-zero values over further heating cycles.

### Heating Logic, Displayed Temperature & Idle Loss (2027-01-01)
Derived from about 27 hours of Home Assistant history plus an energy meter on the heater's supply. These are fits to one unit, not Ariston documentation.

**Heating start and stop.** With target `40` and ECO off, heating follows the average of the four thermistors (`60 10`), not the displayed temperature:

| Run | Average at start | Average at stop | Displayed at start | Duration |
|---|---|---|---|---|
| 1 | 42.4 °C | 45.0 °C | 43.0 °C | 3 min 30 s |
| 2 | 42.4 °C | 45.0 °C | 40.8 °C | 4 min 45 s |
| 3 | 42.4 °C | 45.0 °C | 39.4 °C | 5 min 15 s |

- The switching points lie above the stored target of `40 °C`.
- All idle reheats warmed only the right tank. The left (outlet) tank kept cooling, even when it was the colder one.

**Displayed temperature (`6E 9E`):**

```
raw       = 0.75 × mean(left bottom, left top) + 0.25 × mean(right bottom, right top) − offset
displayed = raw, low-pass filtered with a time constant of about 9 minutes
```

- With the offset at zero, this matched the idle readings to about 0.05 °C.
- The filter usually restarts from the raw value when heating switches on or off, so the display can jump by 1–3 °C.
- The offset is not constant: values between 0 and about 2.5 °C were seen. Its cause is unknown.

**Power and idle loss:**

- **Heating power:** `1601 W` at `240.9 V` (nominal 1.5 kW). Logged heating time × 1601 W gave 0.220 and 0.360 kWh; the meter showed 0.22 and 0.36 kWh.
- **Idle loss:** about `21 W` (0.5 kWh/day) with the water averaging 44 °C and the room at 22 °C, over two full reheat cycles without water use. Ariston's 1.32 kWh/24 h at 65 °C would predict about 27 W.
- **Standby electronics** are not included: the meter showed `0.0 W` between runs, which is below what it can resolve.
- **Do not calculate energy from the thermistors.** During short reheats they rise 2–3 times faster than 1.6 kW could heat the whole tank volume.

**Estimated energy sensor.** The firmware counts heating time × `heating_power_w`; it measures nothing.

- **Voltage is the main error.** The element behaves like a fixed resistance of about `36.2 Ω` (`240.9 V` / `6.647 A`), so power is `V² / 36.2`:

  | Voltage while heating | Real power | Estimate set to 1601 W reads |
  |---|---|---|
  | 207 V (230 V − 10 %) | 1182 W | 35 % too high |
  | 230 V | 1460 W | 10 % too high |
  | 240.9 V | 1601 W | correct |
  | 253 V (230 V + 10 %) | 1766 W | 9 % too low |

- **More precise option:** if Home Assistant has a live mains voltage sensor, calculate `V² / 36.2` there while "Heating" is on. Measure the resistance of your own unit first.
- **Not counted:** standby electronics, heating while the ESP32 is off, and gaps of more than 60 s without a heater reply.
- **Storage:** the total is kept in flash and written at most once a minute, only while it changes. Even non-stop heating would take centuries to wear out the 448 KB storage area (assuming 100,000 erase cycles). A sudden power cut loses about the last minute; a full flash erase resets the total to 0.
- **No reset button, on purpose.** Use a Utility Meter helper in Home Assistant for daily or monthly totals.

**Open questions:**

- Switching points for other targets. With target `48` and ECO off, one run stopped at an average of about 51.8 °C.
- ECO behavior. With target `48` and ECO on, one idle run went from about 43.1 to 46.2 °C, while the stored target stayed at `48`. Another run during water use stopped at about 40 °C and does not fit.
- What drives the display offset. It stayed at zero for about 12 hours, then grew by 0.1–0.2 °C per hour to about 2.1 °C. Switching ECO off did not change it right away.

### First Live Test Pass Criteria (USB Power Bank, `12 V` Wire Disconnected)
Hold off on Level B until all four checks pass in the Level A `DEBUG` log:
1. **Handshake:** `C3 41 52 03 02 0B 00 66` goes out and `C3 14 52 04 1D FE 00 13 5B` (or another valid-checksum `C3 14 52 ...` payload) comes back.
2. **Latency:** Replies arrive well within the `300 ms` inter-frame window (avoids same-length late-reply misattribution between back-to-back `0x25` reads such as `05 21` → `06 21` → `0A 21` → `DD 27`).
3. **Panel state mapping:** Pressing **Power** and **ECO** on the front panel changes `05 21`, `06 21`, and/or `DD 27` as expected.
   Do not skip this: `ariston-esp32` uses `05 21` and `06 21` as on/off values, but `ariston-lydos-uart-research` could not confirm that meaning from its captures.
4. **Temperatures & safety ceiling:** `TSAF` (`60 2D`) reports a believable value (`40–80 °C`) and `Target Temperature` (`79 2D`) matches the front-panel LEDs, allowing for the offsets above.

### Troubleshooting If `CN2` Is Silent
Check these **before declaring `CN2` inactive**:
1. Verify `2N2222A` pinout (confirm E vs C via diode mode) and try toggling `uart_tx_inverted` (`"true"` ↔ `"false"`).
2. With the heater **unplugged**, swap the two wires at **`CN2` Pins 1 and 2** (the 5 V side) — **do not** swap `GPIO16`/`GPIO17` on the ESP32 side, because each leg of the discrete level shifter is unidirectional.
3. Try **`19200 baud, 8E1`** (even parity — reported unverified for a related Lydos board).

### Troubleshooting If Power / ECO / Mode Stay Unknown
The firmware ignores `0x25` replies whose length differs from the expected one. Look for `unexpected len` warnings in the Level A log. The line `0x25 reg=0x.... len=. data=...` shows the raw bytes needed to correct the parser.

### If `CN2` Stays Silent After All Checks
Only if `CN2` remains completely unresponsive after all three checks:
1. **Sniff `CN1` (Power ↔ HMI harness `65115286`):** Determine whether the HMI and Power board communicate over UART/serial or discrete relay/LED drive lines.
2. **Level A fallback (100% passive):** High-impedance tap on the 4 NTC thermistor dividers + indicator LEDs (or clamp CT sensor on mains live for heating state).
3. **Level B fallback:** Optocouplers across the physical tactile switches (`+`, `-`, `ECO`, `Power`) paired with LED state sensing — keeps 100% of factory MCU & thermal safety untouched.

---

## 8. Bill of Materials & Level-Shifter Reference

| Part | Qty | Role | Notes |
|---|---|---|---|
| **ESP32-WROOM-32 DevKit** (30-pin, `RX2=GPIO16`, `TX2=GPIO17` — [photo](docs/images/esp32-wroom-32.jpg)) | 1 | **MCU** | Dedicated hardware `UART2` keeps USB `UART0` boot logs off `CN2`. Matches `esphome/level-a-readonly.yaml`. |
| **`2N2222A` NPN transistor** (TO-92, `E-B-C` flat face toward you) | 1 | **Inverting TX shifter** | Paired with `uart_tx_inverted: "true"` for a `0 V ↔ 5.0 V` TX swing (`MKE02` `VIH min = 3.25 V`). |
| **1/4 W 1% metal-film resistors:** `4× 10 kΩ`, `1× 20 kΩ` | 5 | **5 V ↔ 3.3 V level shifting** | `10 kΩ / 20 kΩ` RX divider (`~3.06 V` with onboard `R5`), plus `10 kΩ` base/pull-down/pull-up resistors for `2N2222A` (or `4.7 kΩ` for the collector pull-up). |
| **`LM2596` (`HW-411`) buck converter** | 1 | **Permanent 12 V → 5 V power** | Feeds ESP32 `VIN` from `+12V` (`CN1` Pin 6) after load-testing the 12 V rail. **Pre-adjust to `5.00 V` on the bench** and lock the trimpot before connecting the ESP32. |
| **Inline 5×20 mm fuse holder + `T315mA` slow-blow glass fuse** | 1 | **`+12 V` cable protection** | Placed as close to the `+12 V` pad as possible. |
| **5-pin JST-XH (2.54 mm) plug + header** | 1 | **Detachable harness pigtail** | `CN2` is ~2.0 mm pitch (narrower than 2.54 mm). Solder 4 thin wires to `CN2` Pins 1–4 + 1 wire to the `+12 V` pad (see [docs/WIRING.md](docs/WIRING.md)) and crimp a keyed 5-pin inline plug. |
| **Perfboard (40 × 60 mm, 14 × 20 holes)** + female pin headers | 1 | **Carrier PCB** | Fits the 30-pin ESP32, level shifter, and JST-XH header (see [docs/PERFBOARD.md](docs/PERFBOARD.md)). |
| **Decoupling capacitors** (`100 µF` + `100 nF`, optional) | 2 | **Power decoupling** | Across `5V`/`GND` at ESP32 `VIN` when using the buck converter. |

### Discrete Level-Shifting Reference (9600 baud — 1× `2N2222A` + 5 resistors)
- **Heater TX (`CN2` Pin 1, 4.7 V) → ESP32 RX (`GPIO16`, 3.3 V):**
  - `CN2 Pin 1` → `10 kΩ` → node (`GPIO16`) → `20 kΩ` → `GND` (`~3.06 V` with onboard `R5`).
- **ESP32 TX (`GPIO17`, 3.3 V) → Heater RX (`CN2` Pin 2, 4.7 V) (`uart_tx_inverted: "true"`):**
  - `GPIO17` → `10 kΩ` → `2N2222A` Base (Middle leg), plus `10 kΩ` Base → `GND`
  - `2N2222A` Emitter (Left leg, flat face toward you) → `GND`
  - `2N2222A` Collector (Right leg) → `CN2 Pin 2` + `10 kΩ` (or `4.7 kΩ`) pull-up to `CN2 Pin 3 (+5V)`.
  - Idles safely at `+5 V` when ESP32 is unpowered or rebooting.

### Optional Future Upgrades (Not Required to Start)
- **4-ch BSS138 level-shifter module** or **`ADuM1201` digital isolator** (if powering externally via USB instead of `CN1` 12 V).
- **Compact fixed-5 V buck** (e.g., Mini-560 5 V) if the `LM2596 HW-411` is physically tight inside the housing.
