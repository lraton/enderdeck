---
id: mobile-app
title: Android Mobile App
---

Turn any Android 8.0+ phone into a landscape USB-cable **EnderDeck** (`EnderDeck-Mobile.apk`) with zero Wi-Fi setup.

## Features

- **Swipeable N-Page × N-Tile Deck**: Swipe horizontally between custom pages (`3×2` to `6×4` tiles) configured in the Companion's **Mobile Phone** Deck Editor, with tap (`click`), long-press (`long`), haptic feedback, and offline caching.
- **Dynamic Active PC Mixer**: Displays only active audio endpoints and running Windows per-app sessions (`Master`, `Mic`, Spotify, Discord, etc.) rather than unused static channels.
- **Smooth Now Playing Progress**: Live-interpolated `mm:ss / mm:ss` progress bar synced from Windows SMTC / macOS media sessions, plus Prev / Play-Pause / Next controls.
- **Terminal-Style AI Agents Console**: Full-width monospace terminal showing live scrolling agent logs (commands, target files, questions) and `[Y] CONFIRM` / `[N] DENY` approval buttons.
- **Display & Hardware Controls**: Adapts card corners to rounded screens, supports AMOLED pure-black mode, keep-screen-awake, immersive fullscreen, auto-dim timeout, landscape lock, and **Hardware Volume Keys Mode** (control PC Master Volume or screen brightness with physical phone buttons).

## USB Cable Setup (No Wi-Fi)

1. Enable **Developer Options → USB Debugging** on Android.
2. Connect your phone to your PC with a USB data cable and accept the RSA debugging prompt.
3. Launch **EnderDeck Companion** on your PC (install ADB in one click from **OS & Permissions** if needed). Companion automatically runs `adb reverse tcp:17351 tcp:17351`.
4. Open **EnderDeck** on Android — it connects automatically.

## Updating the App

- **Via Companion (1-Click USB):** In Companion → **OS & Permissions → App & Firmware Updates**, click **Update Phone over USB (ADB)** to download and install the latest APK in-place (`adb install -r`).
- **In-App Self-Updater:** In the Android app → **Setup → App Updates**, tap **Check Updates** and **Install Latest APK**.

## Building Locally

Requires Android SDK (API 35) and JDK 17:

```bash
gradle -p mobile assembleDebug
# Output: mobile/app/build/outputs/apk/debug/app-debug.apk
```
