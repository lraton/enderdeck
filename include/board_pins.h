#ifndef BOARD_PINS_H
#define BOARD_PINS_H

#include "stm32f2xx_hal.h"

/* Display geometry */
#define LCD_WIDTH   480U
#define LCD_HEIGHT  320U

/* FSMC 16-bit 8080 LCD Base Address (NE1 + A23) */
#define LCD_FSMC_BASE   ((uint32_t)(0x60000000UL | 0x00FFFFFEUL))

/* Backlight PWM: PD12 -> TIM4_CH1 */
#define LCD_BL_PORT     GPIOD
#define LCD_BL_PIN      GPIO_PIN_12
#define LCD_BL_AF       GPIO_AF2_TIM4

/* XPT2046 Resistive Touch (Software SPI) */
#define TOUCH_CS_PORT   GPIOE
#define TOUCH_CS_PIN    GPIO_PIN_6
#define TOUCH_SCK_PORT  GPIOE
#define TOUCH_SCK_PIN   GPIO_PIN_5
#define TOUCH_MISO_PORT GPIOE
#define TOUCH_MISO_PIN  GPIO_PIN_4
#define TOUCH_MOSI_PORT GPIOE
#define TOUCH_MOSI_PIN  GPIO_PIN_3
#define TOUCH_PEN_PORT  GPIOC
#define TOUCH_PEN_PIN   GPIO_PIN_13

/* Rotary Encoder + Push Button */
#define ENC_A_PORT      GPIOA
#define ENC_A_PIN       GPIO_PIN_8
#define ENC_B_PORT      GPIOC
#define ENC_B_PIN       GPIO_PIN_9
#define ENC_BTN_PORT    GPIOC
#define ENC_BTN_PIN     GPIO_PIN_8
#define ENC_EN_PORT     GPIOC
#define ENC_EN_PIN      GPIO_PIN_6

/* Knob RGB LEDs (4x WS2812B) */
#define KNOB_LED_PORT   GPIOC
#define KNOB_LED_PIN    GPIO_PIN_7
#define KNOB_LED_NUM    4U

/* Buzzer */
#define BUZZER_PORT     GPIOD
#define BUZZER_PIN      GPIO_PIN_13

/* PC Serial Link (RS232 / USB-TTL 5-pin TFT header) -> USART2 */
#define PC_UART_TX_PORT GPIOA
#define PC_UART_TX_PIN  GPIO_PIN_2
#define PC_UART_RX_PORT GPIOA
#define PC_UART_RX_PIN  GPIO_PIN_3

/* SD Card (SPI1 + Card Detect) */
#define SD_CS_PORT      GPIOA
#define SD_CS_PIN       GPIO_PIN_4
#define SD_SCK_PORT     GPIOA
#define SD_SCK_PIN      GPIO_PIN_5
#define SD_MISO_PORT    GPIOA
#define SD_MISO_PIN     GPIO_PIN_6
#define SD_MOSI_PORT    GPIOA
#define SD_MOSI_PIN     GPIO_PIN_7
#define SD_CD_PORT      GPIOC
#define SD_CD_PIN       GPIO_PIN_4

/* USB OTG FS Host (USB-A slot) */
#define USB_DM_PORT     GPIOA
#define USB_DM_PIN      GPIO_PIN_11
#define USB_DP_PORT     GPIOA
#define USB_DP_PIN      GPIO_PIN_12

/* Onboard W25Q64 SPI Flash (SPI3) */
#define W25Q_CS_PORT    GPIOB
#define W25Q_CS_PIN     GPIO_PIN_6

#endif /* BOARD_PINS_H */
