# Ariston Velis Evo 80 — Local ESPHome Bridge

Local, cloud-free ESPHome integration for the **Ariston Velis Evo 80 EU** (LED control panel, HMI board `65116357` / `HMI-VEL` `000303006801`, power board `65116249` / `TFE-RL` `000303005800`) over its internal 5 V UART interface (**`CN2`**).

> **Status: Levels A and B work on real hardware (2026-12-30).** `HMI-VEL` (`000303006801`) answers `C3` frames on `CN2`: all 10 read requests got valid replies, and the Power, ECO and target readings followed the front panel. Writes for Power, ECO, Anti-legionella and the target were accepted, read back correctly and matched the panel. Target steps 40, 70 and 80 have not been written yet, and long-term stability is unproven. See [RESEARCH.md](RESEARCH.md#7-first-level-a-verification--troubleshooting-cn2) for the results and [docs/WIRING.md](docs/WIRING.md) for the wiring.

> **Unofficial project.** It is not affiliated with, endorsed by or supported by Ariston. "Ariston" and "Velis" are trademarks of their owner and are used only to identify the compatible hardware. Opening the heater and connecting to `CN2` can void your warranty and may damage the appliance or cause injury. You do this at your own risk.

## Two-Stage Design

- **Level A (`esphome/level-a-readonly.yaml`) — Strictly Read-Only**
  - Compiles **zero** write (`0x33`) code.
  - Reads all 4 tank NTC thermistors (left/right × bottom/top), average temp, panel temp, target temp, `TSAF` max temp, heating state, minutes to target (read `0` even while heating in our tests, see [RESEARCH.md](RESEARCH.md#time-to-target-reads-zero-2026-12-31)), power, ECO, and anti-legionella state.
  - Estimates heating power and energy from heating time × `heating_power_w` (default `1500`). This is not a measurement: real power changes with the square of the mains voltage, and standby use is not counted. If you have a meter, set the value it shows while heating.
- **Level B (`esphome/level-b-control.yaml`) — Read + Safe Write**
  - Adds Home Assistant control for **Power**, **ECO**, **Anti-legionella**, and **Target Temperature**.
  - **Safety-first guarantees:**
    - The heater's own MCU remains 100% responsible for sensor reading, relay driving, `TSAF` max-temperature limits, and physical thermal cutouts.
    - Firmware enforces a strict write register whitelist, **blocks target-temp writes until a valid `TSAF` (`40–80 °C`) has been read**, and only accepts the five target values the panel itself stores (`40` / `48` / `58` / `68` / `77 °C`), never above `TSAF`. Anything else is refused.
    - All switches use `restore_mode: DISABLED` and `optimistic: false` so an ESP reboot never changes heater state; HA state only updates from confirmed read-back (`0x25`).
    - Reads/writes to `0x0000`–`0x0005` (known MCU-reset hazard) are blocked in firmware.

## Repository Structure

```text
.
├── LICENSE                        # MIT License
├── README.md                      # Project overview & quickstart
├── RESEARCH.md                    # Hardware IDs, CN2 pinout, protocol, test results & parts list
├── docs/
│   ├── WIRING.md                  # Disassembly, CN2 table, 2N2222A + 5-resistor schematic & power notes
│   ├── PERFBOARD.md               # Perfboard layout, bench checks & printable box
│   └── images/                    # EXIF-stripped hardware reference photos (control panel, PCBs, ESP32, finished build)
├── hardware/                      # Printable box: hood, sled & cable clamp (STL)
└── esphome/
    ├── secrets.yaml.example       # Copy to esphome/secrets.yaml (gitignored)
    ├── common/
    │   ├── ariston_base.yaml      # Shared UART framing, checksums, read-only polling & telemetry
    │   └── chip_temperature.h     # ESP32 chip temperature reading
    ├── level-a-readonly.yaml      # Level A: Read-only build (no 0x33 write code)
    └── level-b-control.yaml       # Level B: Read + whitelisted write controls
```

## Safety Warning

Water heaters are **mains-powered (230 V AC)** appliances.

1. Always unplug the unit and wait several minutes for internal capacitors to discharge before opening the cover.
2. Verify galvanic isolation between `CN2 GND` and mains `L` / `N` / `PE` with a CAT II/III multimeter before attaching any live hardware.
3. Never power an ESP from `CN2` pin 3 (`+5V`, `78L05A` 100 mA max). Use an isolated USB power bank for bench testing and a dedicated 12 V → 5 V buck from the `+12V` input (`CN1` / `IC3` pin 8) or an isolated external supply for final installation.
4. Always use a **5 V ↔ 3.3 V logic level shifter** (or digital isolator) on `TX`/`RX`.

## Quickstart (Once Hardware Is Verified)

1. Install ESPHome in a local virtual environment (needs [`uv`](https://docs.astral.sh/uv/) and Python 3.12–3.15; both levels compile with ESPHome `2026.12.3`):
   ```bash
   uv venv --python 3.13 .venv
   uv pip install --python .venv/bin/python esphome==2026.12.3
   ```
2. Copy `esphome/secrets.yaml.example` to `esphome/secrets.yaml` and fill in your Wi-Fi / API / OTA keys. Generate the API key with `openssl rand -base64 32`.
3. Edit the `substitutions:` and `esp32:` board block at the top of `esphome/level-a-readonly.yaml` to match your exact ESP board and UART pins (avoiding UART0 boot-log pins).
4. Flash the ESP32 over USB while it is **not connected to the heater**, then verify telemetry with **Level A** first:
   ```bash
   .venv/bin/esphome run esphome/level-a-readonly.yaml
   ```
5. Only after Level A telemetry and `TSAF` readings are verified stable, move to **Level B**:
   ```bash
   .venv/bin/esphome run esphome/level-b-control.yaml
   ```

> **Use `esphome run`, not `esphome upload`.** Both levels use the same device name and therefore the same build folder, so `upload` can send whichever level was compiled last. `run` always recompiles the file you name.

## Credits & References

- Public `C3` UART protocol decoding by contributors on [Elektroda topic 4148462](https://www.elektroda.com/rtvforum/topic4148462.html).
- Register map verification and hardware notes from [`andrei-marinache/ariston-esp32`](https://github.com/andrei-marinache/ariston-esp32) and [`jaspweowaale/ariston-lydos-uart-research`](https://github.com/jaspweowaale/ariston-lydos-uart-research).
