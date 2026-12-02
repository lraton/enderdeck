# TFT35Deck

[![CI](https://img.shields.io/github/actions/workflow/status/lraton/tft35deck/build.yml?branch=main&style=flat-square&logo=githubactions&logoColor=white&label=Build%20Firmware)](https://github.com/lraton/tft35deck/actions/workflows/build.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-10B981?style=flat-square)](LICENSE)
[![MCU](https://img.shields.io/badge/MCU-STM32F207VCT6%20%40%20120MHz-00E5FF?style=flat-square&logo=stmicroelectronics&logoColor=white)](boards/tft35_e3_v30_stm32f207vc.json)
[![RTOS](https://img.shields.io/badge/RTOS-FreeRTOS-8B5CF6?style=flat-square)](include/FreeRTOSConfig.h)
[![GUI](https://img.shields.io/badge/GUI-LVGL%208.4-F59E0B?style=flat-square)](include/lv_conf.h)
[![Target](https://img.shields.io/badge/Board-BTT%20TFT35%20E3%20V3.0-ECF2F8?style=flat-square)](include/board_pins.h)
[![Protocol](https://img.shields.io/badge/Serial-NDJSON%20115200-00E5FF?style=flat-square)](PROTOCOL.md)

**TFT35Deck** turns a **BigTreeTech TFT35 E3 V3.0** (`STM32F207VCT6`) 3D-printer display into a multithreaded desktop **StreamDeck**, **PC Telemetry Monitor**, and **AI Agent Approval Console** with a *Dark Studio Telemetry* LVGL UI, rotary encoder OSD, onboard W25Q64 settings persistence, and read-only SD/USB Host support.

---

## Device UI Previews

| Home Split (Telemetry + Rapid Actions) | Agents (Neofetch-Style Carousel + Confirm/Deny) |
| :---: | :---: |
| ![Home Split View](docs/static/img/screen_home.svg) | ![Agents Neofetch View](docs/static/img/screen_agents.svg) |
| **Stream Deck 4×2 + Floating Approval Banner** | **Quick → Read-Only SD / USB Storage Browser** |
| ![Deck and Overlay](docs/static/img/screen_deck_overlay.svg) | ![Storage Browser](docs/static/img/screen_storage.svg) |

---

## Key Features

- **Multithreaded FreeRTOS Architecture (5 Concurrent Tasks):**
  - `Task_Hardware` (1 ms): Rotary encoder quadrature decoding, short/long press, buzzer chimes, knob LEDs.
  - `Task_Serial` (10 ms): Non-blocking `USART2` NDJSON link (`115200` baud) to the PC companion app.
  - `Task_UI` (5 ms): **LVGL 8.4** over 16-bit FSMC 8080 (`480×320`) with persistent top HUD, bottom dock, and 3 non-blocking overlays (Agent Approval Banner, Encoder Volume/Backlight OSD, Notification Toast).
  - `Task_Demo` (100 ms): Built-in simulator (CPU/RAM/GPU/Temp, 3 concurrent agents, notifications) so you can test everything standalone; automatically disables as soon as a real PC packet arrives.
  - `Task_Storage` (5 ms): Hot-plug **read-only** FatFs mounting for **SD card (`0:`)** and **USB-A flash drive (`1:`)** with offline `DECK.TXT` profile loading.
- **Neofetch-Style Agent Console:** Dedicated full-page viewer per agent with monochrome ASCII art logos (**Antigravity**, **Claude**, **Codex**, **Generic**), live model/uptime metadata, and large **CONFIRM / DENY** buttons.
- **5-Point Touch Calibration & Granular Device Settings:** Automatic 5-point calibration (4 corners + center) on first boot after every firmware flash (or by holding the knob at power-on), plus independent buzzer toggles (**Master**, **Touch**, **Encoder**, **Agent Alert**) persisted on the onboard **W25Q64** SPI Flash — never writes to your SD card.
- **Host-Customizable Over Serial:** Button labels, colors, toggles, telemetry, agent states, and notifications are all driven dynamically via [PROTOCOL.md](PROTOCOL.md).

---

## Architecture

```mermaid
flowchart LR
    PC["PC Companion App / Mock Script"] <-->|"USART2 NDJSON\n115200 baud (RS232 5-pin)"| SER["Task_Serial"]
    SER <--> STATE["Thread-Safe AppState\n(FreeRTOS Mutex)"]
    DEMO["Task_Demo\n(Auto-pauses on PC link)"] --> STATE
    STOR["Task_Storage\nRead-Only SD (0:) & USB (1:)"] --> STATE
    STATE <--> UI["Task_UI (LVGL 8.4)\nFSMC 16-bit + XPT2046"]
    HW["Task_Hardware\nEncoder + Buzzer + LED"] <--> UI
    UI <--> FLASH["Onboard W25Q64 Flash\n(Calibration & Device Settings)"]
```

---

## Hardware Map & Wiring (`TFT35 E3 V3.0`)

| Subsystem | Peripheral / IC | Pins / Notes |
| :--- | :--- | :--- |
| **MCU** | STM32F207VCT6 | 120 MHz Cortex-M3, 8 MHz HSE, 256 KB Flash (`0x08008000` app), 128 KB SRAM |
| **Display** | 480×320 16-bit FSMC | `LCD_BASE = 0x60000000 \| 0x00FFFFFE` (`ST7796S` / `ILI9488` / `NT35310`) |
| **Backlight** | PWM (`TIM4_CH1`) | `PD12` (10%–100%) |
| **Touch** | XPT2046 (Soft-SPI) | `CS=PE6`, `SCK=PE5`, `MISO=PE4`, `MOSI=PE3`, `TPEN=PC13` |
| **Encoder** | Quadrature + Button | `ENCA=PA8`, `ENCB=PC9`, `BTN=PC8`, `ENC_EN=PC6` |
| **Buzzer** | Digital Output | `PD13` |
| **Knob RGB LED** | 4× WS2812B | `PC7` (via `U7` `74LVC1G125` buffer) |
| **PC Serial Link** | `USART2` (`RS232` 5-pin) | `TX=PA2`, `RX=PA3`, `5V`, `GND` |
| **SD Card** | `SPI1` (`0:`, Read-Only) | `SCK=PA5`, `MISO=PA6`, `MOSI=PA7`, `CS=PA4`, `CD=PC4` |
| **USB-A Slot** | `USB_OTG_FS` Host (`1:`, Read-Only) | `DM=PA11`, `DP=PA12` (USB flash drives only — do **not** connect PC-to-PC) |
| **Settings Flash** | W25Q64 (`SPI3`) | `CS=PB6` |

### Power & PC Connection
- **Standalone Power:** Connect **+5 V** and **GND** to the 5-pin **`RS232`** header on the back of the board.
- **PC Data Link:** Connect a 3.3 V / 5 V USB-TTL adapter to `RS232` (`TX ↔ RX`, `RX ↔ TX`, `GND ↔ GND`, `5V ↔ 5V`).

---

## Building & Flashing

### Build with PlatformIO
```bash
pio run
```
The post-build script (`scripts/post_rename_bin.py`) generates the bootloader-ready image at:
- `build_out/BIGTREE_TFT35_V3.0_E3.TFT35Deck.bin` (linked at `0x08008000` for the stock 32 KB BTT SD bootloader).

### Flash via SD Card
1. Copy `build_out/BIGTREE_TFT35_V3.0_E3.TFT35Deck.bin` to the root of a **FAT32** SD card.
   *(If your stock BTT bootloader expects the exact filename `BIGTREE_TFT35_V3.0_E3.bin`, rename the copied file on the SD card before inserting.)*
2. Insert the SD card into the TFT35 E3 V3.0 and power on (+5 V).
3. The bootloader flashes the binary and renames it to `*.CUR`.
4. Complete the **5-point touch calibration** (runs automatically once per new firmware build).

---

## Offline Customization (`DECK.TXT`)

Place a `DECK.TXT` file in the root of your SD card (`0:/DECK.TXT`) or USB flash drive (`1:/DECK.TXT`) with one NDJSON `btn_set` command per line:
```json
{"t":"btn_set","p":0,"i":0,"id":"vscode","lbl":"VS Code","col":58623,"on":0}
{"t":"btn_set","p":0,"i":1,"id":"build","lbl":"Build","col":1096065,"on":0}
```

---

## Companion App & Protocol

- Wire protocol specification: [PROTOCOL.md](PROTOCOL.md)
- Python USB-TTL test simulator: [tools/mock_companion.py](tools/mock_companion.py)
- Cross-platform Companion App plan (Windows / macOS / Linux): [companion/README.md](companion/README.md)

## License

MIT — see [LICENSE](LICENSE).
