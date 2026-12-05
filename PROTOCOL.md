# EnderDeck Serial Protocol (NDJSON)

Transport: **USART2** (`PA2` TX, `PA3` RX on the 5-pin `RS232` header) at **115200 baud, 8N1** (configurable to `230400`), newline-delimited JSON (`\n`).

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
- **Now Playing Track:**
  `{"t":"track","title":"Midnight Telemetry","artist":"EnderDeck Synth","pct":42}`
- **Agent Status / Approval Request:**
  `{"t":"agent","id":"a1","name":"Antigravity","kind":"antigravity","model":"Gemini Pro","st":"wait","msg":"Run git push?"}`
  `kind` values: `"antigravity"`, `"claude"`, `"codex"`, `"copilot"`, `"cursor"`, `"generic"`
  `st` values: `"idle"`, `"run"`, `"wait"`, `"done"`, `"err"`
- **PC Notification Toast:**
  `{"t":"notify","app":"GitHub","title":"PR Merged","body":"main passed CI"}`
- **Customize Deck Button (`p` = page 0..1, `i` = index 0..7, `col` = RGB hex integer):**
  `{"t":"btn_set","p":0,"i":0,"id":"browser","lbl":"Browser","col":3718648,"on":0}`
- **Knob RGB LED Override:**
  `{"t":"led","m":0}` (`0=Cyan Breath`, `1=Agent Chase`, `2=Amber Pulse`, `3=Rainbow`)
- **4-Channel Mixer Update (`ch`: 0=Master, 1=Mic, 2=Headset, 3=Music):**
  `{"t":"mix","ch":0,"v":70,"m":0}`
- **Remote TFT Config Read / Write (`save:1` persists to W25Q64 Flash):**
  `{"t":"cfg_get"}`
  `{"t":"cfg_set","bright":85,"led_en":1,"led_mode":0,"beep_m":1,"beep_t":1,"beep_e":1,"beep_a":1,"style":0,"dim":0,"knob":0,"save":1}`

## EnderDeck → PC Messages

- **Hello / Keepalive (every 5s):**
  `{"t":"hello","fw":"0.6.0","hw":"TFT35_E3_V3.0","name":"EnderDeck"}`
- **Device Config Sync (reply to `cfg_get` / `cfg_set`):**
  `{"t":"cfg_sync","bright":80,"led_en":1,"led_mode":0,"beep_m":1,"beep_t":1,"beep_e":1,"beep_a":1,"style":0,"dim":0,"knob":0,"baud":0}`
- **Deck Button Press:**
  `{"t":"btn","id":"browser","ev":"click"}` (or `"long"`)
- **Agent Confirm / Deny:**
  `{"t":"agent_resp","id":"a1","act":"confirm"}` (or `"deny"`)
- **Volume / Mute / Mic Change:**
  `{"t":"vol_set","v":68,"m":0,"mic":0}`
- **Mixer Channel Change:**
  `{"t":"mix_set","ch":3,"v":45,"m":0}`
- **Media Control:**
  `{"t":"media","cmd":"prev"}` (`"prev"`, `"play"`, `"next"`)
