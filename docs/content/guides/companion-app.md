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

## Planned Desktop Responsibilities

- **Auto-Discovery**: Scans serial ports at `115200` baud for `{"t":"hello","hw":"TFT35_E3_V3.0"}`.
- **Telemetry**: Pushes CPU, RAM, GPU, and temperature every 1 s (`sys`).
- **Audio & Media**: Syncs OS master volume, mute, mic mute, and media keys (`vol` ↔ `vol_set` / `media`).
- **Agent Hooks**: Connects **Antigravity**, **Claude Code**, **Cursor**, **Codex CLI**, and **GitHub Copilot** so Confirm/Deny taps on the touchscreen resolve real tool approvals.
