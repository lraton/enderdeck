---
id: hardware-wiring
title: Hardware Wiring & Power
---

## Powering Standalone (5 V)

Connect **+5 V** and **GND** to the 5-pin **`RS232`** header on the back of the TFT35 E3 V3.0 (any 5 V USB power supply or PC USB 5 V rail works).

:::warning USB-A Slot Warning
The front **USB-A** receptacle is wired as a **USB Host** (`USB_OTG_FS`) for flash drives only. Do **not** connect it to a PC USB port with a USB-A-to-A cable.
:::

## PC Serial Link (`USART2`)

Connect a 3.3 V / 5 V **USB-TTL adapter** (CP2102, CH340, FT232) to the 5-pin `RS232` header:

| TFT35 `RS232` Pin | MCU Pin | USB-TTL Adapter |
| :--- | :--- | :--- |
| `5V` | — | `5V` |
| `GND` | — | `GND` |
| `TX` | `PA2` | `RX` |
| `RX` | `PA3` | `TX` |

## Complete Board Pinout

| Subsystem | Pins |
| :--- | :--- |
| FSMC 16-bit LCD | `PD0, PD1, PD4, PD5, PD7, PD8..10, PD14..15, PE2, PE7..15` |
| Backlight PWM | `PD12` (`TIM4_CH1`) |
| Touch (XPT2046) | `CS=PE6`, `SCK=PE5`, `MISO=PE4`, `MOSI=PE3`, `TPEN=PC13` |
| Encoder | `ENCA=PA8`, `ENCB=PC9`, `BTN=PC8`, `ENC_EN=PC6` |
| Buzzer | `PD13` |
| SD Card (`SPI1`) | `CS=PA4`, `SCK=PA5`, `MISO=PA6`, `MOSI=PA7`, `CD=PC4` |
| USB Host (`FS`) | `DM=PA11`, `DP=PA12` |
| W25Q64 (`SPI3`) | `CS=PB6`, `SCK=PB3`, `MISO=PB4`, `MOSI=PB5` |
