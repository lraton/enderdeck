---
id: ui-ux-design
title: UI & UX Design
---

The **Obsidian Studio** interface is tuned specifically for a **480×320 resistive touchscreen (XPT2046)** paired with a **physical rotary encoder**.

## 3-Layer Concurrent Layout

1. **Persistent Top HUD (34 px)**: Mode (`DEMO`/`LIVE`/`OFFL`), live `CPU`/`RAM`, `SD`/`USB` mount badges, tappable **Agents Pill** (turns amber on `WAIT!`), and tappable **Volume** pill.
2. **Active Viewport (480×234 px)**:
   - **Home**: 2×2 hero telemetry cards (22 px bold metrics + accent strip) alongside 2×2 rapid actions and a live Agents spotlight.
   - **Deck**: 4×2 button grid with 2 pages.
   - **Agents**: Full-page **Neofetch-style** carousel (`< Prev` / `Next >`) with custom 8×8 Unicode block-art logos and large **CONFIRM / DENY** buttons.
   - **Quick**: Sub-tabs for **Controls**, **[Device Settings](../reference/device-settings.md)**, and **Storage**.
3. **Non-Blocking Overlays**:
   - **Approval Banner**: Appears over any screen when an agent needs confirmation (`CONFIRM`, `DENY`, or `Later`).
   - **Encoder OSD**: Rotating the knob adjusts Master Volume (or Backlight after long-press) and shows a 1.5 s translucent bar; short-press toggles Mute.
   - **Notification Toast**: Slides below the HUD for 3.5 s without blocking taps.

![Home Split View](/img/screen_home.svg)
