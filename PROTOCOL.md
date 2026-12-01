# TFT35Deck Serial Protocol (NDJSON)

Transport: **USART2** (`PA2` TX, `PA3` RX on the 5-pin `RS232` header) at **115200 baud, 8N1**, newline-delimited JSON (`\n`).

## PC → TFT35 Messages

Receiving any valid packet automatically marks the PC as connected and disables built-in Demo Mode.

- **Heartbeat:**
  `{"t":"hb"}`
- **PC Telemetry:**
  `{"t":"sys","cpu":34,"ram":62,"gpu":18,"tmp":54}`
- **Volume & Media State:**
  `{"t":"vol","v":72,"m":0,"mic":0,"play":1}`
- **Agent Status / Approval Request:**
  `{"t":"agent","id":"a1","name":"Antigravity","kind":"antigravity","model":"Gemini Pro","st":"wait","msg":"Run git push?"}`
  `kind` values: `"antigravity"`, `"claude"`, `"codex"`, `"copilot"`, `"generic"`
  `st` values: `"idle"`, `"run"`, `"wait"`, `"done"`, `"err"`
- **PC Notification Toast:**
  `{"t":"notify","app":"GitHub","title":"PR Merged","body":"main passed CI"}`
- **Customize Deck Button (`p` = page 0..1, `i` = index 0..7, `col` = RGB hex integer):**
  `{"t":"btn_set","p":0,"i":0,"id":"vscode","lbl":"VS Code","col":58623,"on":0}`
- **Knob RGB LED Override:**
  `{"t":"led","m":0}` (`0=Cyan Breath`, `1=Agent Chase`, `2=Amber Pulse`, `3=Rainbow`)

## TFT35 → PC Messages

- **Hello / Keepalive (every 5s):**
  `{"t":"hello","fw":"0.3.0","hw":"TFT35_E3_V3.0"}`
- **Deck Button Press:**
  `{"t":"btn","id":"vscode","ev":"click"}`
- **Agent Confirm / Deny:**
  `{"t":"agent_resp","id":"a1","act":"confirm"}` (or `"deny"`)
- **Volume / Mute / Mic Change:**
  `{"t":"vol_set","v":68,"m":0,"mic":0}`
- **Media Control:**
  `{"t":"media","cmd":"prev"}` (`"prev"`, `"play"`, `"next"`)
