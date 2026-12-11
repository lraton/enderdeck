# EnderDeck Mobile (Android Landscape USB Deck)

Native Android **landscape** companion client for **EnderDeck** that mirrors the full TFT35 E3 V3.0 experience over a **USB cable** (no Wi-Fi required).

## Features
- **Landscape Deck Grid (2×8)**: Tap (`click`) and long-press (`long`) macro tiles synced directly from EnderDeck Companion, with haptic feedback and offline button persistence.
- **PC Telemetry & Clock**: Live CPU, RAM, GPU, Temp, Disk, Network DL/UL, and process count.
- **4-Channel Audio Mixer & Now Playing**: Control Master, Mic, Headset, and Music volumes/mutes plus Prev / Play-Pause / Next media transport.
- **AI Agents & Notifications**: Live Claude / Antigravity / Cursor / Codex status and one-tap Confirm / Deny prompts.
- **Phone-Specific Settings**: Keep Screen Awake, Immersive Fullscreen, AMOLED Pure Black mode, Brightness & Auto-Dim timeout, Landscape orientation lock, and Hardware Volume Keys mode (use phone volume buttons as a PC Master Volume or Brightness rotary knob!).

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
