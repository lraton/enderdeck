---
id: serial-protocol
title: Serial Protocol (NDJSON)
---

Transport: **`USART2`** (`PA2` TX, `PA3` RX) at **`115200` baud, 8N1**, newline-delimited JSON (`\n`).

## PC → TFT35 Messages

Receiving any valid message marks the PC as `LIVE` and pauses Demo Mode.

| Type (`t`) | Example | Description |
| :--- | :--- | :--- |
| `hb` | `{"t":"hb"}` | Keepalive heartbeat |
| `sys` | `{"t":"sys","cpu":34,"ram":62,"gpu":18,"tmp":54}` | PC telemetry (0–100%, °C) |
| `vol` | `{"t":"vol","v":72,"m":0,"mic":0,"play":1}` | Master volume, mute, mic, play state |
| `agent` | `{"t":"agent","id":"a1","name":"Antigravity","kind":"antigravity","model":"Gemini Pro","st":"wait","msg":"Run git push?"}` | Upsert agent (`kind`: `antigravity`, `claude`, `codex`, `copilot`, `generic`; `st`: `idle`, `run`, `wait`, `done`, `err`) |
| `notify` | `{"t":"notify","app":"GitHub","title":"PR Merged","body":"CI passed"}` | Push toast notification |
| `btn_set` | `{"t":"btn_set","p":0,"i":0,"id":"vscode","lbl":"VS Code","col":58623,"on":0}` | Customize deck button (`p`: 0–1, `i`: 0–7, `col`: 24-bit RGB int) |
| `led` | `{"t":"led","m":0}` | Set knob LED mode (0–3) |

## TFT35 → PC Messages

| Type (`t`) | Example | Trigger |
| :--- | :--- | :--- |
| `hello` | `{"t":"hello","fw":"0.3.0","hw":"TFT35_E3_V3.0"}` | Boot & every 5 s |
| `btn` | `{"t":"btn","id":"vscode","ev":"click"}` | Deck / Home button tap |
| `agent_resp` | `{"t":"agent_resp","id":"a1","act":"confirm"}` | Agent `confirm` or `deny` |
| `vol_set` | `{"t":"vol_set","v":68,"m":0,"mic":0}` | Volume slider, mute, or encoder |
| `media` | `{"t":"media","cmd":"play"}` | `prev`, `play`, or `next` |
