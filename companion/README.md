# EnderDeck Companion App (Tauri v2)

Cross-platform desktop tray application (**Windows / macOS / Linux**) built with **Tauri v2 (Rust + React/TypeScript)** that connects to the TFT35 E3 V3.0 over **USB-TTL / RS232 (`USART2` @ 115200 baud, NDJSON)**.

## Features
- **System Tray + Autostart**: Runs quietly in the tray (`Open EnderDeck Settings`, `Reconnect Serial`, `Quit`), with OS login autostart toggle.
- **Visual Deck Editor (2×8) + `DECK.TXT` Export**: Edit button labels, colors, IDs, and PC actions (`App`, `Shell`, `URL`, `Media`) with a searchable **Installed Applications picker** (Windows Start Menu, macOS `/Applications`, Linux `.desktop` entries), sync live via `btn_set`, or export `DECK.TXT` for offline SD/USB use.
- **Remote TFT35 Settings (`cfg_set` / `cfg_sync`)**: Configure Backlight, Knob Mode, WS2812B LED mode/enable, 4 Buzzer toggles, UI Style, Auto-Dim, and save directly to onboard W25Q64 Flash.
- **1s PC Telemetry & Clock Sync**: Pushes CPU, RAM, Disk, Network DL/UL, Process count (`sys`), and local clock/date (`time`).
- **Local AI Agents HTTP Bridge (`127.0.0.1:17350`) + Auto-Setup Hooks**: Automatically detects installed AI agents (**Antigravity**, **Claude Code**, **Cursor**, **Codex CLI**) and installs/removes lifecycle hooks in one click, alongside `POST /agent`, `GET /agent/:id/status`, and `POST /notify`.
- **OS & Permissions Diagnostics**: Built-in tab checking Windows COM ports, macOS Accessibility/Automation, and Linux `dialout`/`uucp` group & X11/Wayland status.

## Building & Running

### Prerequisites
- **Node.js 20+** and **npm**
- **Rust (`rustup` / `cargo`)**:
  - Windows: `winget install Rustlang.Rustup`
  - macOS / Linux: `curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh`
  - Linux system libs (Debian/Ubuntu): `sudo apt install libwebkit2gtk-4.1-dev libappindicator3-dev librsvg2-dev patchelf libudev-dev`

### Commands
```bash
cd companion
npm install
npm run tauri dev      # Run tray app in dev mode
npm run tauri build    # Build native installer (.exe/.msi, .dmg, .deb/.AppImage)
```
