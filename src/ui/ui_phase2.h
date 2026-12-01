#ifndef UI_PHASE2_H
#define UI_PHASE2_H

#include <stdint.h>
#include <stdbool.h>
#include "hal/led_ws2812.h"

typedef void (*ui_cal_request_cb_t)(void);

void ui_phase2_init(uint8_t initial_brightness,
                    led_mode_t initial_led_mode,
                    bool w25q_present,
                    ui_cal_request_cb_t on_calibrate);

void ui_phase2_set_brightness(uint8_t pct, bool show_osd);
void ui_phase2_set_led_mode(led_mode_t mode);
void ui_phase2_set_touch_xy(bool pressed, int16_t x, int16_t y);
void ui_phase2_tick(uint32_t now_ms);

#endif /* UI_PHASE2_H */
