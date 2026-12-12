# EnderDeck Protocol (NDJSON)

Transports:
- **TFT35 Serial:** **USART2** (`PA2` TX, `PA3` RX on the 5-pin `RS232` header) at **115200 baud, 8N1** (configurable to `230400`).
- **Android USB Bridge:** TCP over `adb reverse` (`127.0.0.1:17351`), newline-delimited JSON (`\n`).

## PC → EnderDeck Messages

Receiving any valid packet automatically marks the PC as connected (`LIVE`).

- **Heartbeat:**
  `{"t":"hb"}`
- **PC Telemetry:**
  `{"t":"sys","cpu":34,"ram":62,"gpu":18,"tmp":54,"disk":71,"rx":3,"tx":3,"procs":312}`
  (`disk`, `rx`, `tx`, and `procs` are optional.)
- **Clock & Date:**
  `{"t":"time","hm":"19:46","dt":"Mer 2 Dic"}`
- **Volume & Media State:**
  `{"t":"vol","v":72,"m":0,"mic":0,"play":1}`
- **Now Playing Track (`pos_ms` / `dur_ms` / `play` used for smooth progress):**
  `{"t":"track","title":"Midnight Telemetry","artist":"EnderDeck Synth","pct":42,"pos_ms":84000,"dur_ms":200000,"play":1}`
- **Agent Status / Approval Request:**
  `{"t":"agent","id":"a1","name":"Antigravity","kind":"antigravity","model":"Gemini Pro","st":"wait","msg":"ASK: Approve git push?"}`
  `kind` values: `"antigravity"`, `"claude"`, `"codex"`, `"copilot"`, `"cursor"`, `"generic"`
  `st` values: `"idle"`, `"run"`, `"wait"`, `"done"`, `"err"`
- **Agent Terminal Log Line (Android USB):**
  `{"t":"agent_log","id":"a1","ts":"17:45:12","st":"run","line":"$ git status"}`
- **PC Notification Toast:**
  `{"t":"notify","app":"GitHub","title":"PR Merged","body":"main passed CI"}`
- **Mobile Multi-Page Grid Layout (Android USB):**
  `{"t":"deck_layout","pages":[{"p":0,"name":"Apps","cols":4,"rows":2},{"p":1,"name":"Dev","cols":5,"rows":3}]}`
- **Customize Deck Button (`p` = page 0..N, `i` = index 0..N, `col` = RGB hex integer):**
  `{"t":"btn_set","p":0,"i":0,"id":"browser","lbl":"Browser","col":3718648,"on":0}`
- **Knob RGB LED Override:**
  `{"t":"led","m":0}` (`0=Cyan Breath`, `1=Agent Chase`, `2=Amber Pulse`, `3=Rainbow`)
- **4-Channel Mixer Update (`ch`: 0=Master, 1=Mic, 2=Headset, 3=Music):**
  `{"t":"mix","ch":0,"v":70,"m":0}`
- **Dynamic Active Mixer List (Android USB):**
  `{"t":"mix_list","chs":[{"id":"master","name":"Master","kind":"out","v":72,"m":0},{"id":"app:spotify.exe","name":"Spotify","kind":"app","v":65,"m":0}]}`
- **Remote TFT Config Read / Write / Calibrate (`save:1` persists to W25Q64 Flash):**
  `{"t":"cfg_get"}`
  `{"t":"cfg_set","bright":85,"led_en":1,"led_mode":0,"beep_m":1,"beep_t":1,"beep_e":1,"beep_a":1,"style":0,"dim":0,"knob":0,"start_mod":0,"start_page":0,"save":1}`
  `{"t":"cal"}`

## EnderDeck → PC Messages

- **Hello / Keepalive (every 5s; `caps` optional for Android USB):**
  `{"t":"hello","fw":"1.0.0-beta.1","hw":"TFT35_E3_V3.0","name":"EnderDeck"}`
  `{"t":"hello","fw":"1.0.0-beta.1","hw":"ANDROID_USB","name":"EnderDeck Mobile","caps":{"n_pages":true,"grid":true,"dyn_mixer":true,"term_agents":true}}`
- **Device Config Sync (reply to `cfg_get` / `cfg_set`):**
  `{"t":"cfg_sync","bright":80,"led_en":1,"led_mode":0,"beep_m":1,"beep_t":1,"beep_e":1,"beep_a":1,"style":0,"dim":0,"knob":0,"baud":0,"start_mod":0,"start_page":0}`
- **Deck Button Press:**
  `{"t":"btn","id":"browser","ev":"click"}` (or `"long"`)
- **Agent Confirm / Deny:**
  `{"t":"agent_resp","id":"a1","act":"confirm"}` (or `"deny"`)
- **Volume / Mute / Mic Change:**
  `{"t":"vol_set","v":68,"m":0,"mic":0}`
- **Mixer Channel Change (`ch` for TFT35, `id` + `ch` for Android dynamic mixer):**
  `{"t":"mix_set","ch":3,"v":45,"m":0}`
  `{"t":"mix_set","id":"app:spotify.exe","ch":2,"v":45,"m":0}`
- **Media Control:**
  `{"t":"media","cmd":"prev"}` (`"prev"`, `"play"`, `"next"`)
