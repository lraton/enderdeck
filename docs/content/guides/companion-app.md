---
id: companion-app
title: Companion App Guide
---

The cross-platform desktop companion app (**Windows / macOS / Linux**) bridges your OS with EnderDeck over [NDJSON Serial & USB](../reference/serial-protocol.md).

## Desktop Companion Features

- **Auto-Discovery & Instant Sync**: Scans serial ports (`115200` / `230400` baud) and watches Android USB ADB tunnels (`127.0.0.1:17351`), automatically syncing your Deck layout, active AI agents, and PC audio on connect.
- **TFT35 & N-Page Mobile Deck Editor**: Switch between **TFT35 (4×2 · 2 Pages)** and **Mobile Phone (N Pages × N Tiles)** (`3×2` to `6×4`), assign installed apps, shell commands, URLs, or media keys, or export `DECK.TXT` for offline Flash installation.
- **Dynamic Active Audio & Live Media**: Syncs Master & Mic volume plus active Windows per-app audio sessions (`IAudioSessionManager2`), and extrapolates Windows SMTC `LastUpdatedTime()` so track progress bars update smoothly while playing.
- **Auto-Setup AI Agent Hooks (`127.0.0.1:17350`)**: Detects **Antigravity**, **Claude Code**, **Cursor**, and **Codex CLI**, installs lifecycle hooks (`PreToolUse`, `PostToolUse`, `PermissionRequest`, `Notification`, `Stop`), and streams commands, filenames, and approval questions to your deck.
- **Native PC Connect / Disconnect Notifications**: Displays native OS notifications on your PC when a TFT35 or Android phone connects or disconnects (with a **Test PC Notification** button in **OS & Permissions**).
- **Android USB Bridge & Auto-Updater**: Includes a **1-Click Android ADB Installer** and **Update Phone over USB (ADB)** (`adb install -r`) alongside Companion & TFT35 firmware update checks.
- **Remote TFT35 Settings**: Configure backlight, knob mode, WS2812B LEDs, buzzers, UI style, auto-dim, startup page/subpage, and 5-point touch calibration directly from the desktop.

## Testing Without Hardware (`mock_companion.py`)

You can simulate live telemetry and agent approval requests with Python:

```bash
pip install pyserial
python tools/mock_companion.py COM5
```
