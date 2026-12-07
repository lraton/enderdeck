<p align="center">
  <img src="docs/static/img/logo.svg" alt="EnderDeck Logo" width="84" height="84" />
</p>

<h1 align="center">EnderDeck</h1>

[![CI Firmware](https://img.shields.io/github/actions/workflow/status/lraton/tft35deck/build.yml?branch=main&style=flat-square&logo=githubactions&logoColor=white&label=Firmware)](https://github.com/lraton/tft35deck/actions/workflows/build.yml)
[![CI Companion](https://img.shields.io/github/actions/workflow/status/lraton/tft35deck/companion.yml?branch=main&style=flat-square&logo=githubactions&logoColor=white&label=Companion)](https://github.com/lraton/tft35deck/actions/workflows/companion.yml)
[![Releases](https://img.shields.io/github/v/release/lraton/tft35deck?include_prereleases&style=flat-square&color=4ADE80&label=Downloads)](https://github.com/lraton/tft35deck/releases)
[![License: MIT](https://img.shields.io/badge/License-MIT-3FD975?style=flat-square)](LICENSE)
[![MCU](https://img.shields.io/badge/MCU-STM32F207VCT6%20%40%20120MHz-38BDF8?style=flat-square&logo=stmicroelectronics&logoColor=white)](boards/tft35_e3_v30_stm32f207vc.json)
[![RTOS](https://img.shields.io/badge/RTOS-FreeRTOS-A78BFA?style=flat-square)](include/FreeRTOSConfig.h)
[![GUI](https://img.shields.io/badge/GUI-LVGL%208.4-F59E0B?style=flat-square)](include/lv_conf.h)
[![Target](https://img.shields.io/badge/Board-BTT%20TFT35%20E3%20V3.0-F1F5F9?style=flat-square)](include/board_pins.h)
[![Protocol](https://img.shields.io/badge/Serial-NDJSON%20115200-3FD975?style=flat-square)](PROTOCOL.md)

**EnderDeck** turns a **BigTreeTech TFT35 E3 V3.0** (`STM32F207VCT6`) 3D-printer display into a multithreaded desktop **StreamDeck**, **PC Telemetry Monitor**, **4-Channel Audio Mixer & Music Controller**, and **AI Agent Approval Console** with a vertical-module / horizontal-page LVGL UI, rotary encoder OSD, onboard W25Q64 settings persistence, and read-only SD/USB Host support.

<p align="center">
  <img src="docs/static/img/enderdeck_tft35_demo.gif" alt="EnderDeck running on BigTreeTech TFT35 E3 V3.0" />
</p>

---

## Device UI Previews

| Deck (4×2 Icon Grid · Vertical & Horizontal Scroll) | Telemetry (4 Circular Arcs + Network Chart + Disk) |
| :---: | :---: |
| ![Deck View](docs/static/img/screen_deck.svg) | ![Telemetry View](docs/static/img/screen_telemetry.svg) |
| **Audio Mixer (4 Vertical Faders + Music Player)** | **AI Agents (ASCII Art Carousel + Confirm / Deny)** |
| ![Audio Mixer View](docs/static/img/screen_mixer.svg) | ![Agents View](docs/static/img/screen_agents.svg) |
| **Read-Only SD (0:) & USB (1:) Storage Browser** | **Floating Agent Approval Overlay** |
| ![Storage Browser](docs/static/img/screen_storage.svg) | ![Approval Overlay](docs/static/img/screen_deck_overlay.svg) |

---

## Desktop Companion App (Windows · macOS · Linux)

The cross-platform **EnderDeck Companion** (built with **Tauri v2 + Rust + React**) runs quietly in your system tray and automatically syncs your Deck layout, active AI agents, two-way **Master & Mic volume**, **Now Playing** track metadata, and live PC telemetry on connect. It also includes a **cross-platform installed app picker**, **one-click AI agent hook setup** (`http://127.0.0.1:17350` for Antigravity, Claude Code, Cursor, and Codex CLI), and remote configuration for every TFT setting — including **Startup Page & Subpage** and **5-point touch calibration**.

> Download pre-built binaries (`.bin` firmware + `.exe`/`.msi` Windows, `.dmg` macOS, `.deb`/`.AppImage` Linux) from **[GitHub Releases](https://github.com/lraton/tft35deck/releases)**.

### Windows 11 — Deck Editor & Icon Customization
![EnderDeck Companion on Windows 11](docs/static/img/companion_windows.png)

### macOS — Remote TFT Settings, Startup Subpage & Touch Calibration
![EnderDeck Companion on macOS](docs/static/img/companion_macos.png)

### Linux — Serial Bridge, Diagnostics & Permissions
![EnderDeck Companion on Linux](docs/static/img/companion_linux.png)

---

## Key Features

- **Vertical Modules + Horizontal Pages:**
  - Swipe vertically (or tap the right-edge pill rail) to switch between **6 modules**: **Deck**, **Telemetry**, **Audio & Music**, **AI Agents**, **Storage**, and **Settings**.
  - Swipe horizontally (or tap the bottom pill dots) to flip pages within each module (e.g., Deck Page 1/2, Audio Faders ↔ Music Player, Agents carousel, SD ↔ USB).
  - **Blinking Green HUD Link Dot & Startup Splashscreen:** Branded LVGL startup splashscreen (EnderDeck monogram + boot progress bar, tap to skip), instant visual link indicator next to the top clock (blinking green when `LIVE`, solid red when offline), and configurable **Startup Page & Subpage**.
- **Multithreaded FreeRTOS Architecture:**
  - `Task_Hardware` (1 ms): Rotary encoder quadrature decoding, short/long press, buzzer chimes, knob WS2812B LEDs.
  - `Task_Serial` (10 ms): Mutex-protected, non-blocking `USART2` NDJSON link (`115200` baud) to the PC companion app.
  - `Task_UI` (5 ms): **LVGL 8.4** over 16-bit FSMC 8080 (`480×320`) with persistent 26 px top status bar and 3 non-blocking overlays (Agent Approval Banner, Encoder Volume/Backlight OSD, Notification Toast).
  - `Task_Storage` (5 ms): Hot-plug **read-only** FatFs mounting for **SD card (`0:`)** and **USB-A flash drive (`1:`)** with offline `DECK.TXT` profile loading.
- **ASCII-Art AI Agent Console & Auto-Setup Hooks:** Full-page horizontal carousel per active agent with monochrome/tinted ASCII logos (**Claude**, **Antigravity**, **Cursor**, **GitHub Copilot**, **Codex**, **Generic**), live model/uptime metadata, and large **CONFIRM / DENY** buttons — paired with the Companion's **Auto-Setup Agent Hooks** scanner for one-click hook installation.
- **5-Point Touch Calibration & Granular Device Settings:** Automatic 5-point calibration (4 corners + center) on first boot after every firmware flash (or by holding the knob at power-on), plus independent buzzer toggles (**Master**, **Touch**, **Encoder**, **Agent Alert**) persisted on the onboard **W25Q64** SPI Flash — never writes to your SD card.
- **Host-Customizable Over Serial:** Button labels, colors, toggles, telemetry, mixer, track metadata, clock, agent states, and notifications are all driven dynamically via [PROTOCOL.md](PROTOCOL.md).

---

## Architecture

```mermaid
flowchart LR
    PC["PC Companion App / Mock Script"] <-->|"USART2 NDJSON\n115200 baud (RS232 5-pin)"| SER["Task_Serial"]
    SER <--> STATE["Thread-Safe AppState\n(FreeRTOS Mutex)"]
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
- **PC Data Link (USB-TTL):** Connect a 3.3 V / 5 V USB-TTL adapter to `RS232` (`TX ↔ RX`, `RX ↔ TX`, `GND ↔ GND`, `5V ↔ 5V`).
- **Using an ESP32 as a USB-TTL Bridge:** Tie `EN` (or `RST`) to `GND` on the ESP32 to hold the MCU in reset, and wire **straight** (`TFT TX → ESP32 TX0`, `TFT RX → ESP32 RX0`, `GND → GND`).

---

## Building & Flashing

### Build with PlatformIO
```bash
pio run
```
The post-build script (`scripts/post_rename_bin.py`) generates the bootloader-ready image at:
- `build_out/BIGTREE_TFT35_V3.0_E3.EnderDeck.bin` (linked at `0x08008000` for the stock 32 KB BTT SD bootloader).

### Flash via SD Card
1. Copy `build_out/BIGTREE_TFT35_V3.0_E3.EnderDeck.bin` to the root of a **FAT32** SD card.
   *(If your stock BTT bootloader expects the exact filename `BIGTREE_TFT35_V3.0_E3.bin`, rename the copied file on the SD card before inserting.)*
2. Insert the SD card into the TFT35 E3 V3.0 and power on (+5 V).
3. The bootloader flashes the binary and renames it to `*.CUR`.
4. Complete the **5-point touch calibration** (runs automatically once per new firmware build).

---

## Offline Customization (`DECK.TXT`)

Export `DECK.TXT` from the Companion App (or create it manually) and place it in the root of a FAT32 SD card (`0:/DECK.TXT`) or USB flash drive (`1:/DECK.TXT`) with one NDJSON `btn_set` command per line:
```json
{"t":"btn_set","p":0,"i":0,"id":"browser","lbl":"Browser","col":3718648,"on":0}
{"t":"btn_set","p":0,"i":1,"id":"terminal","lbl":"Terminal","col":4184437,"on":0}
```
On insert or boot, EnderDeck installs the layout once into onboard **W25Q64 Flash** (tracked by CRC32), so you can safely remove the SD/USB afterward — or leave it inserted without re-applying on reboot unless the file changes.

---

## Companion App & Protocol

- Wire protocol specification: [PROTOCOL.md](PROTOCOL.md)
- Python USB-TTL test simulator: [tools/mock_companion.py](tools/mock_companion.py)
- Cross-platform Companion App plan (Windows / macOS / Linux): [companion/README.md](companion/README.md)

## Roadmap / TODO

- [ ] **Mobile Display Mode (Phone as Deck):** Use a smartphone or tablet in place of the TFT35 hardware screen to run the EnderDeck UI over the local network.
- [ ] **Homelab Firmware & Docker Companion (e.g., ZimaOS):** Add homelab-focused TFT35 views (server health, containers, services) paired with a Docker Compose Companion service and web UI for configuring it directly on a server/homelab.

---

## License

MIT — see [LICENSE](LICENSE).
