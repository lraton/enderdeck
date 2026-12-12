# EnderDeck Mobile (Android Landscape USB Deck)

Native Android **landscape** companion client for **EnderDeck** that turns your phone into a customizable USB-cable StreamDeck (no Wi-Fi required).

## Features

- **Horizontal Swipeable Deck (`N` Pages × `N` Tiles)**: Swipe horizontally between custom pages (`3×2` to `6×4` tiles) synced from EnderDeck Companion, with tap (`click`), long-press (`long`), haptic feedback, and offline persistence.
- **PC Telemetry & Clock**: Live CPU, RAM, GPU, Temp, Disk, Network DL/UL, and process count.
- **Dynamic Active PC Mixer & Smooth Now Playing**: Shows only active PC audio channels (Master, Mic, and active Windows app sessions) with live-interpolated track progress (`mm:ss / mm:ss`) and media transport.
- **Terminal-Style AI Agents**: Full-width monospace terminal showing live agent logs and `[Y] CONFIRM` / `[N] DENY` approval buttons.
- **Phone-Specific Settings & Updates**: Keep Screen Awake, Immersive Fullscreen, AMOLED Pure Black mode, Brightness & Auto-Dim timeout, Landscape orientation lock, Hardware Volume Keys mode, and an **App Updates** card for in-app APK self-updates (plus 1-click USB updates from Companion).

## USB Cable Setup (No Wi-Fi)

1. On Android, enable **Developer Options → USB Debugging**.
2. Connect your phone to your PC with a USB data cable and accept the USB Debugging prompt.
3. Launch **EnderDeck Companion** on your PC (Windows, macOS, or Linux). The Companion automatically runs `adb reverse tcp:17351 tcp:17351` and starts the USB bridge on `127.0.0.1:17351`.
4. Open **EnderDeck** on Android — it connects automatically.

*(Manual fallback if `adb` is not in your PATH: `adb reverse tcp:17351 tcp:17351`)*

## Building the APK Locally

Requires Android SDK (API 35) and JDK 17:

```bash
gradle -p mobile assembleDebug
# Output: mobile/app/build/outputs/apk/debug/app-debug.apk
```
