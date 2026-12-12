<p align="center">
  <img src="docs/static/img/logo.svg" alt="EnderDeck Logo" width="84" height="84" />
</p>

<h1 align="center">EnderDeck</h1>

<p align="center">
  <a href="https://github.com/lraton/enderdeck/actions/workflows/build.yml"><img src="https://img.shields.io/github/actions/workflow/status/lraton/enderdeck/build.yml?branch=main&style=flat-square&logo=githubactions&logoColor=white&label=Firmware" alt="Firmware CI" /></a>
  <a href="https://github.com/lraton/enderdeck/actions/workflows/companion.yml"><img src="https://img.shields.io/github/actions/workflow/status/lraton/enderdeck/companion.yml?branch=main&style=flat-square&logo=githubactions&logoColor=white&label=Companion" alt="Companion CI" /></a>
  <a href="https://github.com/lraton/enderdeck/actions/workflows/android.yml"><img src="https://img.shields.io/github/actions/workflow/status/lraton/enderdeck/android.yml?branch=main&style=flat-square&logo=android&logoColor=white&label=Android%20APK" alt="Android CI" /></a>
  <a href="https://github.com/lraton/enderdeck/releases"><img src="https://img.shields.io/github/v/release/lraton/enderdeck?include_prereleases&style=flat-square&color=4ADE80&label=Releases" alt="Releases" /></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-MIT-3FD975?style=flat-square" alt="License: MIT" /></a>
</p>

**EnderDeck** turns a **BigTreeTech TFT35 E3 V3.0** (`STM32F207VCT6`) or an **Android phone over USB** into a tactile desktop **StreamDeck**, **PC Telemetry Monitor**, **Audio Mixer & Media Controller**, and **AI Agent Approval Console**, powered by a cross-platform **Tauri v2 Companion** on Windows, macOS, and Linux.

<p align="center">
  <img src="docs/static/img/enderdeck_tft35_demo.gif" alt="EnderDeck TFT35 Demo" />
</p>

> Pre-built binaries (`.bin` firmware, `.exe`/`.msi` Windows, Universal `.dmg` macOS, `.deb`/`.AppImage` Linux, and `EnderDeck-Mobile.apk` Android) are available on **[GitHub Releases](https://github.com/lraton/enderdeck/releases)**.

---

## Components at a Glance

| Component | Target | Transport | Highlights |
| :--- | :--- | :--- | :--- |
| **Desktop Companion** | Windows · macOS · Linux | Serial + ADB TCP | Tray app, TFT35 & N-page Mobile Deck Editor, dynamic audio, AI agent hooks, OS alerts |
| **Android Mobile App** | Android 8.0+ (Landscape) | USB Cable (`127.0.0.1:17351`) | Swipeable N×N deck pages, active PC mixer, terminal AI agents, in-app & USB updates |
| **TFT35 Firmware** | BTT TFT35 E3 V3.0 (`STM32F207VC`) | `USART2` (`115200`/`230400`) | FreeRTOS + LVGL 8.4 UI, rotary encoder OSD, W25Q64 settings flash, read-only SD/USB |

---

## 1. Desktop Companion (`companion/`)

Built with **Tauri v2 + Rust + React**, the Companion runs quietly in your system tray and keeps your connected deck synchronized in real time:

- **Dual-Target Deck Editor**: Switch between **TFT35 (4×2 · 2 Pages)** and **Mobile Phone (N Pages × N Tiles)** — add, rename, or remove pages, pick grid sizes (`3×2` up to `6×4`), assign installed apps, shell commands, URLs, or media keys, or export `DECK.TXT`.
- **Dynamic Active Audio & Live Media**: Syncs Master & Mic volume plus active per-app Windows audio sessions (`IAudioSessionManager2`), and extrapolates Windows SMTC `LastUpdatedTime()` so track progress bars tick smoothly while playing.
- **One-Click AI Agent Hooks (`127.0.0.1:17350`)**: Auto-detects **Antigravity**, **Claude Code**, **Cursor**, and **Codex CLI**, streams rich tool/command/question logs, and routes approval requests (`PreToolUse`, `PermissionRequest`, `Notification`) to your deck.
- **Native PC Notifications & Android USB Bridge**: Fires OS connect/disconnect notifications on your PC, auto-runs `adb reverse tcp:17351`, includes a **1-Click ADB Installer**, and supports **1-click Android APK updates over USB** (`adb install -r`).

<details>
<summary>Companion Screenshots (Windows 11 · macOS · Linux)</summary>

| Windows 11 | macOS | Linux |
| :---: | :---: | :---: |
| ![Windows](docs/static/img/companion_windows.png) | ![macOS](docs/static/img/companion_macos.png) | ![Linux](docs/static/img/companion_linux.png) |

</details>

See [companion/README.md](companion/README.md) and the [Companion App Guide](docs/content/guides/companion-app.md).

---

## 2. Android Mobile App (`mobile/` · `EnderDeck-Mobile.apk`)

Turn any Android 8.0+ phone into a landscape USB-cable EnderDeck with zero Wi-Fi setup:

- **Horizontal Swipeable Deck (`N` Pages × `N` Tiles)**: Swipe horizontally between custom pages (`3×2` to `6×4` tiles) with tap (`click`), long-press (`long`), haptic feedback, and offline caching.
- **Dynamic Active PC Mixer & Smooth Now Playing**: Displays only active PC audio channels (Master, Mic, and running Windows apps) alongside live-interpolated track progress (`mm:ss / mm:ss`) and media transport.
- **Terminal-Style AI Agents Console**: Monospace terminal view with live scrolling agent logs and `[Y] CONFIRM` / `[N] DENY` approval buttons.
- **Display & Hardware Controls**: Adapts card corners to your phone's rounded screen, supports AMOLED pure-black mode, keep-screen-awake, auto-dim, landscape lock, and **Hardware Volume Keys Mode** (control PC Master Volume or screen brightness).
- **In-Place Updates**: Update over USB via Companion (`adb install -r`) or directly in-app from **Setup → App Updates**.

See [mobile/README.md](mobile/README.md) for USB Debugging setup and local Gradle builds.

---

## 3. TFT35 E3 V3.0 Firmware (`src/`)

Multithreaded **FreeRTOS + LVGL 8.4** firmware for the BigTreeTech TFT35 E3 V3.0 (`STM32F207VCT6` @ 120 MHz):

- **6-Module Touch + Encoder UI**: Vertical swipe / pill rail across **Deck**, **Telemetry**, **Audio & Music**, **AI Agents**, **Storage**, and **Settings**, with horizontal subpages, rotary encoder OSD, and 4× WS2812B knob LEDs.
- **W25Q64 Flash Persistence & Calibration**: Stores 5-point touch calibration and granular buzzer/LED/startup settings on onboard SPI Flash without writing to your SD card.
- **Read-Only SD (`0:`) & USB (`1:`)**: Hot-plug FatFs browser and offline `DECK.TXT` profile loader tracked by CRC32.

<details>
<summary>TFT35 UI Previews (6 Screens)</summary>

| Deck | Telemetry | Audio Mixer |
| :---: | :---: | :---: |
| ![Deck](docs/static/img/screen_deck.svg) | ![Telemetry](docs/static/img/screen_telemetry.svg) | ![Mixer](docs/static/img/screen_mixer.svg) |
| **AI Agents** | **Storage Browser** | **Approval Overlay** |
| ![Agents](docs/static/img/screen_agents.svg) | ![Storage](docs/static/img/screen_storage.svg) | ![Overlay](docs/static/img/screen_deck_overlay.svg) |

</details>

<details>
<summary>TFT35 Hardware Map, Wiring & Flashing</summary>

| Subsystem | Peripheral / IC | Pins / Notes |
| :--- | :--- | :--- |
| **MCU** | STM32F207VCT6 | 120 MHz Cortex-M3, 256 KB Flash (`0x08008000` app), 128 KB SRAM |
| **Display** | 480×320 16-bit FSMC | `LCD_BASE = 0x60000000 \| 0x00FFFFFE`, Backlight PWM `PD12` |
| **Touch** | XPT2046 (Soft-SPI) | `CS=PE6`, `SCK=PE5`, `MISO=PE4`, `MOSI=PE3`, `TPEN=PC13` |
| **Encoder / Buzzer / LED** | Quadrature + WS2812B | `ENCA=PA8`, `ENCB=PC9`, `BTN=PC8`, `Buzzer=PD13`, `LED=PC7` |
| **PC Serial Link** | `USART2` (`RS232` 5-pin) | `TX=PA2`, `RX=PA3`, `5V`, `GND` (`115200` / `230400` baud) |
| **Storage & Flash** | SD (`SPI1`) / USB / W25Q64 | SD `0:` (Read-Only), USB `1:` (Read-Only), W25Q64 `CS=PB6` |

1. Build with PlatformIO: `pio run` → outputs `build_out/BIGTREE_TFT35_V3.0_E3.EnderDeck.bin`.
2. Copy the `.bin` to a **FAT32** SD card root (rename to `BIGTREE_TFT35_V3.0_E3.bin` if your stock bootloader requires it), insert, and power on (`+5 V` on `RS232`).
3. Complete the **5-point touch calibration** on first boot.

</details>

---

## Documentation & Links

- Wire protocol specification: [PROTOCOL.md](PROTOCOL.md)
- Companion App guide: [companion/README.md](companion/README.md) · [docs/content/guides/companion-app.md](docs/content/guides/companion-app.md)
- Android Mobile App guide: [mobile/README.md](mobile/README.md) · [docs/content/guides/mobile-app.md](docs/content/guides/mobile-app.md)
- Python serial test simulator: [tools/mock_companion.py](tools/mock_companion.py)

## Roadmap

- [x] **Mobile Display Mode (Phone as Deck):** Landscape Android APK (`mobile/`) over USB cable (`adb reverse tcp:17351 tcp:17351`).
- [ ] **Homelab Firmware & Docker Companion:** Homelab-focused TFT35 views paired with a Docker Compose Companion service and web UI.

## License

MIT — see [LICENSE](LICENSE).
