#ifndef TOUCH_XPT2046_H
#define TOUCH_XPT2046_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    float ax;
    float bx;
    float cx;
    float ay;
    float by;
    float cy;
    uint8_t valid;
} touch_cal_t;

void touch_init(void);
bool touch_is_pressed(void);
bool touch_read_raw(uint16_t *raw_x, uint16_t *raw_y);
bool touch_read_xy(int16_t *x, int16_t *y);

void touch_set_calibration(const touch_cal_t *cal);
void touch_get_calibration(touch_cal_t *cal);

/**
 * @brief Run blocking 4-point crosshair calibration directly on FSMC LCD.
 * @return true if calibration succeeded and coefficients were updated.
 */
bool touch_calibrate_interactive(void);

#endif /* TOUCH_XPT2046_H */
