---
id: architecture
title: Firmware Architecture
---

TFT35Deck is built on **STM32CubeF2 HAL**, **FreeRTOS**, and **LVGL 8.4**, linked at **`0x08008000`** to preserve the stock 32 KB BigTreeTech SD-card bootloader.

## Multithreaded Task Model

```mermaid
flowchart LR
    PC["PC Companion / Mock"] <-->|"USART2 NDJSON\n115200 baud"| SER["Task_Serial (Prio 3, 10ms)"]
    SER <--> STATE["AppState (FreeRTOS Mutex)"]
    DEMO["Task_Demo (Prio 1, 100ms)"] --> STATE
    STOR["Task_Storage (Prio 1, 5ms)"] --> STATE
    STATE <--> UI["Task_UI (Prio 2, 5ms)"]
    HW["Task_Hardware (Prio 3, 1ms)"] <--> UI
```

| Task | Priority | Period | Responsibility |
| :--- | :---: | :---: | :--- |
| `Task_Hardware` | 3 | 1 ms | Quadrature encoder, button short/long press, buzzer, knob LEDs |
| `Task_Serial` | 3 | 10 ms | `USART2` RX/TX ring buffer + [NDJSON parser](../reference/serial-protocol.md) |
| `Task_UI` | 2 | 5 ms | LVGL 8.4 flush over 16-bit FSMC, XPT2046 touch, overlays |
| `Task_Demo` | 1 | 100 ms | Standalone simulator (auto-pauses when PC link is active) |
| `Task_Storage` | 1 | 5 ms | Hot-plug read-only FatFs for SD (`0:`) and USB-A Host (`1:`) |

## Storage Split

- **Onboard W25Q64 (SPI3)**: Stores touch calibration, brightness, and buzzer flags with CRC32.
- **SD Card (`SPI1`, `0:`) & USB-A (`USB_OTG_FS`, `1:`)**: Mounted strictly **`_FS_READONLY = 1`** so media is never modified.
