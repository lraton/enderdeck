#ifndef LED_WS2812_H
#define LED_WS2812_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    LED_MODE_CYAN_BREATH = 0,
    LED_MODE_AGENT_CHASE = 1,
    LED_MODE_AMBER_ALERT = 2,
    LED_MODE_RAINBOW     = 3,
    LED_MODE_SOLID       = 4,
    LED_MODE_COUNT       = 4
} led_mode_t;

void led_init(void);
void led_set_mode(led_mode_t mode);
led_mode_t led_get_mode(void);
const char *led_get_mode_name(led_mode_t mode);

void led_set_enabled(bool enabled);
void led_set_test_override(uint8_t test_mode); /* 0=Auto, 1=Red, 2=Green, 3=Blue, 4=Off */
void led_set_solid(uint8_t r, uint8_t g, uint8_t b);
void led_set_brightness(uint8_t pct);
void led_flash_feedback(uint8_t r, uint8_t g, uint8_t b, uint16_t duration_ms);

void led_update(uint32_t now_ms);
void led_dma_irq_handler(void);

#endif /* LED_WS2812_H */
