---
id: device-settings
title: Device Settings & Calibration
---

All device settings are stored with a CRC32 checksum in the last 4 KB sector of the onboard **W25Q64** SPI Flash — never on your SD card.

## Audio & Buzzer (`Settings → Page 1`)

| Setting | Default | Behavior |
| :--- | :---: | :--- |
| `Buzzer Master` | ON | Global mute/unmute for all chimes |
| `Touch Click` | ON | 12 ms tactile click on UI buttons |
| `Encoder Beep` | ON | 15 ms feedback on knob press / long-press |
| `Agent Alert` | ON | 40 ms chime when an agent enters `WAITING` |

## Appearance, Power & Serial (`Settings → Page 2`)

| Setting | Options | Behavior |
| :--- | :--- | :--- |
| `Style` | `Rounded`, `Flat`, `Minimal` | Card & border appearance preset |
| `Auto-Dim` | `Off`, `60s`, `180s`, `300s` | Dims backlight to 15% on idle; wakes on touch, knob, or agent alert |
| `Serial` | `115200`, `230400` | Live `USART2` baud rate |
| `Knob Mode` | `Volume`, `Backlight` | Default rotary encoder target (in `Settings → Page 1` or knob long-press) |

## 5-Point Touch Calibration

- Runs **automatically** on first boot after flashing a new firmware build (`fw_build_id`).
- Can be triggered anytime from **`Settings → Page 2 → 5-Pt Touch Calibrate`**, or by **holding the encoder button at power-on**.
