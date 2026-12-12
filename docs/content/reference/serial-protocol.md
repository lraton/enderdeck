---
id: serial-protocol
title: Serial & USB Protocol (NDJSON)
---

Transports:
- **TFT35 Serial:** **`USART2`** (`PA2` TX, `PA3` RX) at **`115200` baud, 8N1** (configurable to `230400`).
- **Android USB Bridge:** TCP over `adb reverse` (`127.0.0.1:17351`), newline-delimited JSON (`\n`).

## PC → EnderDeck Messages

Receiving any valid message marks the PC as `LIVE`.

| Type (`t`) | Example | Description |
| :--- | :--- | :--- |
| `hb` | `{"t":"hb"}` | Keepalive heartbeat |
| `sys` | `{"t":"sys","cpu":34,"ram":62,"gpu":18,"tmp":54,"disk":71,"rx":3,"tx":3,"procs":312}` | PC telemetry (`disk`, `rx`, `tx`, `procs` optional) |
| `time` | `{"t":"time","hm":"19:46","dt":"Mer 2 Dic"}` | Status bar clock & date |
| `vol` | `{"t":"vol","v":72,"m":0,"mic":0,"play":1}` | Master volume, mute, mic, play state |
| `track` | `{"t":"track","title":"Midnight Telemetry","artist":"EnderDeck","pct":42,"pos_ms":84000,"dur_ms":200000,"play":1}` | Now Playing metadata & live timeline |
| `agent` | `{"t":"agent","id":"a1","name":"Antigravity","kind":"antigravity","model":"Gemini Pro","st":"wait","msg":"ASK: Approve git push?"}` | Upsert agent (`kind`: `antigravity`, `claude`, `codex`, `copilot`, `cursor`, `generic`; `st`: `idle`, `run`, `wait`, `done`, `err`) |
| `agent_log` | `{"t":"agent_log","id":"a1","ts":"17:45:12","st":"run","line":"$ git status"}` | Terminal log entry (Android USB) |
| `notify` | `{"t":"notify","app":"GitHub","title":"PR Merged","body":"CI passed"}` | Push toast notification |
| `deck_layout` | `{"t":"deck_layout","pages":[{"p":0,"name":"Apps","cols":4,"rows":2}]}` | Multi-page grid layout (Android USB) |
| `btn_set` | `{"t":"btn_set","p":0,"i":0,"id":"browser","lbl":"Browser","col":3718648,"on":0}` | Customize deck button (`p`: 0–N, `i`: 0–N, `col`: 24-bit RGB int) |
| `led` | `{"t":"led","m":0}` | Set knob LED mode (0–3) |
| `mix` | `{"t":"mix","ch":0,"v":70,"m":0}` | 4-channel mixer update (`ch`: 0–3) |
| `mix_list` | `{"t":"mix_list","chs":[{"id":"master","name":"Master","kind":"out","v":72,"m":0}]}` | Dynamic active audio channels (Android USB) |
| `cfg_get` | `{"t":"cfg_get"}` | Request current device settings |
| `cfg_set` | `{"t":"cfg_set","bright":85,"led_en":1,"style":0,"start_mod":0,"start_page":0,"save":1}` | Apply device settings (`save: 1` writes W25Q64 Flash) |
| `cal` | `{"t":"cal"}` | Trigger 5-point touch calibration on TFT35 |

## EnderDeck → PC Messages

| Type (`t`) | Example | Trigger |
| :--- | :--- | :--- |
| `hello` | `{"t":"hello","fw":"1.0.0-beta.1","hw":"TFT35_E3_V3.0","name":"EnderDeck"}` | Boot & every 5 s (`caps` included by `ANDROID_USB`) |
| `cfg_sync` | `{"t":"cfg_sync","bright":80,"led_en":1,"style":0,"start_mod":0,"start_page":0}` | Reply to `cfg_get` / `cfg_set` |
| `btn` | `{"t":"btn","id":"browser","ev":"click"}` | Deck button tap (`click` or `long`) |
| `agent_resp` | `{"t":"agent_resp","id":"a1","act":"confirm"}` | Agent `confirm` or `deny` |
| `vol_set` | `{"t":"vol_set","v":68,"m":0,"mic":0}` | Volume slider, mute, or encoder |
| `mix_set` | `{"t":"mix_set","id":"app:spotify.exe","ch":2,"v":45,"m":0}` | Mixer slider or mute (`id` used for dynamic mixer) |
| `media` | `{"t":"media","cmd":"play"}` | `prev`, `play`, or `next` |
