#ifndef LCD_FSMC_H
#define LCD_FSMC_H

#include <stdint.h>
#include <stdbool.h>
#include "board_pins.h"

typedef enum {
    LCD_DRV_UNKNOWN = 0,
    LCD_DRV_ST7796S = 1,
    LCD_DRV_ILI9488 = 2,
    LCD_DRV_NT35310 = 3
} lcd_driver_id_t;

/* RGB565 helper macro */
#define RGB565(r, g, b) ((uint16_t)((((r) & 0xF8U) << 8) | (((g) & 0xFCU) << 3) | (((b) & 0xF8U) >> 3)))

/* Dark Studio Telemetry palette */
#define COL_BG          RGB565(0x0B, 0x0E, 0x14)
#define COL_CARD        RGB565(0x15, 0x1A, 0x24)
#define COL_BORDER      RGB565(0x26, 0x30, 0x44)
#define COL_TEXT        RGB565(0xEC, 0xF2, 0xF8)
#define COL_MUTED       RGB565(0x8B, 0x97, 0xAB)
#define COL_CYAN        RGB565(0x00, 0xE5, 0xFF)
#define COL_EMERALD     RGB565(0x10, 0xB9, 0x81)
#define COL_AMBER       RGB565(0xF5, 0x9E, 0x0B)
#define COL_ROSE        RGB565(0xF4, 0x3F, 0x5E)
#define COL_VIOLET      RGB565(0x8B, 0x5C, 0xF6)

/**
 * @brief Initialize FSMC, detect LCD controller, configure 480x320 RGB565 landscape, and start backlight PWM.
 * @return Detected controller enum.
 */
lcd_driver_id_t lcd_init(void);

/** @return Raw 16-bit controller ID read during lcd_init(). */
uint16_t lcd_get_raw_id(void);

/** @return Human-readable controller name string. */
const char *lcd_get_driver_name(void);

/** @brief Set backlight duty cycle (0..100%). */
void lcd_set_backlight(uint8_t percent);

/** @brief Set active GRAM write window (inclusive coordinates). */
void lcd_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);

/** @brief Fast FSMC pixel burst for LVGL display flush. */
void lcd_flush_pixels(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, const uint16_t *pixels);

/** @brief Fill a solid rectangle. */
void lcd_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

/** @brief Draw a 1px rectangle outline. */
void lcd_draw_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

/** @brief Draw a horizontal line. */
void lcd_draw_hline(uint16_t x, uint16_t y, uint16_t w, uint16_t color);

/** @brief Draw a single 8x16 ASCII character at (x, y) with integer scale (1 or 2). */
void lcd_draw_char(uint16_t x, uint16_t y, char c, uint16_t fg, uint16_t bg, uint8_t scale);

/** @brief Draw a null-terminated ASCII string at (x, y) with integer scale (1 or 2). */
void lcd_draw_string(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg, uint8_t scale);

#endif /* LCD_FSMC_H */
