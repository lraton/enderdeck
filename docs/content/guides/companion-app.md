---
id: companion-app
title: Companion App Guide
---

The cross-platform desktop companion app (**Windows / macOS / Linux**) bridges your OS with EnderDeck over [NDJSON Serial](../reference/serial-protocol.md).

## Testing Today with `mock_companion.py`

Before building the full tray app, you can simulate live telemetry, agent approval requests, and notifications with Python:

```bash
pip install pyserial
python tools/mock_companion.py COM5
```

## Desktop Companion Features

- **Auto-Discovery & Instant Sync**: Scans serial ports (`115200` / `230400` baud) and automatically syncs your saved 16-button Deck, active AI agents, and current PC Master/Mic volume as soon as the TFT35 or Android phone connects.
- **Device Connect / Disconnect Notifications**: Native OS notifications (and in-app toasts) alert you whenever your TFT35 or Android USB Mobile Deck connects or disconnects (configurable in **OS & Permissions**).
- **Android USB Cable Mode (`EnderDeck-Mobile.apk`)**: Plug in any Android 8.0+ phone over USB with USB Debugging enabled — use the **1-Click Android ADB Installer** in **OS & Permissions** to automatically bridge `127.0.0.1:17351` with zero Wi-Fi required.
- **Visual 2×8 Deck Editor & App Picker**: Customize labels, colors, IDs, and PC actions (`App`, `Shell`, `URL`, `Media`) with a searchable **Installed Applications** picker (Windows, macOS, Linux), or export `DECK.TXT` for offline Flash installation.
- **Auto-Setup AI Agent Hooks (`127.0.0.1:17350`)**: Automatically detects installed **Antigravity**, **Claude Code**, **Cursor**, and **Codex CLI** setups and installs/removes lifecycle hooks in one click for live status and touchscreen Confirm/Deny prompts.
- **1 s Telemetry, Clock & Two-Way Audio**: Streams CPU, RAM, Disk, Network DL/UL, and local time, plus two-way OS Master/Mic volume, mute, and Now Playing media controls across Windows, macOS, and Linux.
- **Remote TFT35 Settings & Update Checker**: Configure backlight, knob mode, WS2812B LEDs, buzzers, UI style, auto-dim, startup page/subpage, and 5-point touch calibration directly from the desktop, with automatic release update checks.
