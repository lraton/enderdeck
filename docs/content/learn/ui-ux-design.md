---
id: ui-ux-design
title: UI & UX Design
---

The **EnderDeck** interface is tuned for a **480×320 resistive touchscreen (XPT2046)** paired with a **physical rotary encoder**.

![EnderDeck TFT35 E3 V3.0 Demo](/img/enderdeck_tft35_demo.gif)

## Vertical Modules + Horizontal Pages

1. **Top Status Bar (26 px)**: Clock/uptime, date or `LIVE`/`OFFL` status, tappable **Agents** readout (amber on `wait!`), `CPU`/`RAM` percentages, tappable **Volume** readout, and tappable `SD`/`USB` mount badges.
2. **Vertical Module Rail (6 Modules)**: Swipe vertically (or tap the right-edge pill rail) to switch between:
   - **Deck** (2 horizontal pages): 4×2 icon+label macro cards.
   - **Telemetry**: 4 circular arc gauges (`CPU`, `RAM`, `GPU`, `TEMP`), dual-series `NETWORK` line chart, and `DISK` + `UPTIME` + `PROCS` card.
   - **Audio & Music** (2 horizontal pages): 4 vertical channel faders (`MASTER`, `MIC`, `HEADSET`, `MUSIC`) with per-channel mute buttons, plus a **Music Player** page.
   - **AI Agents** (horizontal carousel): Full-page ASCII-art viewer (**Claude**, **Antigravity**, **Cursor**, **Copilot**, **Codex**, **Generic**) with live model/uptime and **CONFIRM / DENY** buttons.
   - **Storage** (2 horizontal pages): Read-only **SD (`0:`)** and **USB (`1:`)** file browsers.
   - **Settings** (2 horizontal pages): Backlight, knob mode, granular buzzer switches, UI style preset, auto-dim, baud rate, and 5-point touch calibration.
3. **Non-Blocking Overlays**:
   - **Approval Banner**: Appears over any screen when an agent needs confirmation (`CONFIRM`, `DENY`, or `Later`).
   - **Encoder OSD**: Rotating the knob adjusts Master Volume (or Backlight after long-press) and shows a 1.5 s translucent bar; short-press toggles Mute.
   - **Notification Toast**: Slides below the status bar for 3.5 s without blocking taps.

![Deck View](/img/screen_deck.svg)
![Telemetry View](/img/screen_telemetry.svg)
![Audio Mixer View](/img/screen_mixer.svg)
![Agents View](/img/screen_agents.svg)
![Storage View](/img/screen_storage.svg)
