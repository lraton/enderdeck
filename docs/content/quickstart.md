---
id: quickstart
title: Quick Start
sidebar_position: 1
---

Get **EnderDeck** running on a **BigTreeTech TFT35 E3 V3.0** (`STM32F207VCT6`) in under 5 minutes.

## 1. Build the Firmware

```bash
pio run
```

PlatformIO outputs the bootloader-compatible image at:

```text
build_out/BIGTREE_TFT35_V3.0_E3.EnderDeck.bin
```

## 2. Flash via SD Card

1. Format an SD card as **FAT32**.
2. Copy `BIGTREE_TFT35_V3.0_E3.EnderDeck.bin` to the SD root (rename it to `BIGTREE_TFT35_V3.0_E3.bin` if required by your stock BTT bootloader).
3. Insert the SD card and power the board with **+5 V** on the `RS232` header — see [Hardware Wiring](guides/hardware-wiring.md).
4. Complete the **5-point touch calibration** (4 corners + center), which runs automatically once per new firmware build.

## 3. Connect Your PC

1. Connect a USB-TTL adapter (`115200` baud default, configurable to `230400` in the **Settings** module).
2. Test live telemetry, notifications, and agent approvals using the [Companion App Guide](guides/companion-app.md), or customize buttons offline via [Offline Profiles (`DECK.TXT`)](guides/offline-profiles.md).
