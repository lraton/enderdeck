# EnderDeck Companion App (Planned)

Cross-platform desktop tray application (**Windows / macOS / Linux**) that connects to the TFT35 E3 V3.0 over **USB-TTL / RS232 (`USART2` @ 115200 baud, NDJSON)** and bridges OS telemetry, app launching, media/volume, notifications, and AI agent approvals.

## Planned Architecture

- **Transport Layer:** Serial port auto-discovery (looks for `{"t":"hello","hw":"TFT35_E3_V3.0"}` handshake) + reconnect watchdog + heartbeat (`{"t":"hb"}`).
- **Telemetry Provider:** Polls CPU, RAM, GPU, and temperature every 1s and pushes `{"t":"sys",...}`.
- **Audio & Media Bridge:** Syncs OS master volume, mute, mic mute, and media keys (`prev` / `play` / `next`) bidirectionally (`vol` ↔ `vol_set` / `media`).
- **Deck Action Launcher:** Maps button IDs (`vscode`, `terminal`, `browser`, etc.) to user-configured apps, shell commands, or keyboard shortcuts, and pushes custom layouts via `btn_set`.
- **AI Agent Hooks:** Local HTTP/WebSocket or CLI hook listener for **Antigravity**, **Claude Code**, and **Codex CLI** that forwards status updates (`agent`) and blocks on **Confirm / Deny** (`agent_resp`) from the touchscreen.
- **Notification Forwarder:** Forwards desktop toast notifications (`notify`).

## Protocol & Testing Today

- Full wire specification: [PROTOCOL.md](../PROTOCOL.md)
- Immediate Python simulator for testing over USB-TTL: [tools/mock_companion.py](../tools/mock_companion.py)
