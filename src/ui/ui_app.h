#ifndef UI_APP_H
#define UI_APP_H

#include <stdint.h>
#include <stdbool.h>

typedef void (*ui_cal_cb_t)(void);
typedef void (*ui_cfg_save_cb_t)(void);

void ui_app_init(ui_cal_cb_t on_calibrate, ui_cfg_save_cb_t on_cfg_save);
void ui_app_show_osd(const char *title, uint8_t value, bool muted);
void ui_app_on_touch(bool pressed, int16_t x, int16_t y);
void ui_app_tick(uint32_t now_ms);

#endif /* UI_APP_H */
