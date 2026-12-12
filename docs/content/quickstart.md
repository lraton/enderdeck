---
id: quickstart
title: Quick Start
sidebar_position: 1
---

Get **EnderDeck** running on a **BigTreeTech TFT35 E3 V3.0** (`STM32F207VCT6`) or an **Android phone over USB** in under 5 minutes.

## Option A: TFT35 E3 V3.0 Hardware

### 1. Build or Download the Firmware

Download `BIGTREE_TFT35_V3.0_E3.EnderDeck.bin` from [Downloads](/downloads), or build it locally with PlatformIO:

```bash
pio run
```

PlatformIO outputs the bootloader-compatible image at `build_out/BIGTREE_TFT35_V3.0_E3.EnderDeck.bin`.

### 2. Flash via SD Card

1. Format an SD card as **FAT32**.
2. Copy `BIGTREE_TFT35_V3.0_E3.EnderDeck.bin` to the SD root (rename it to `BIGTREE_TFT35_V3.0_E3.bin` if required by your stock BTT bootloader).
3. Insert the SD card and power the board with **+5 V** on the `RS232` header — see [Hardware Wiring](guides/hardware-wiring.md).
4. Complete the **5-point touch calibration** (4 corners + center), which runs automatically once per new firmware build.

### 3. Connect Your PC

1. Connect a USB-TTL adapter (`115200` baud default, configurable to `230400` in **Settings**).
2. Install and run the [Companion App](guides/companion-app.md), or customize buttons offline via [Offline Profiles (`DECK.TXT`)](guides/offline-profiles.md).

## Option B: Android Phone over USB

1. Install `EnderDeck-Mobile.apk` from [Downloads](/downloads) and enable **Developer Options → USB Debugging**.
2. Launch **EnderDeck Companion** on your PC and plug in your phone via USB — see the [Android Mobile App Guide](guides/mobile-app.md).
