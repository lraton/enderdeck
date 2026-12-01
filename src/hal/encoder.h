#ifndef ENCODER_H
#define ENCODER_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    ENC_BTN_NONE = 0,
    ENC_BTN_SHORT_PRESS,
    ENC_BTN_LONG_PRESS
} enc_btn_event_t;

void encoder_init(void);

/** @brief Poll quadrature pins and button; call frequently (e.g. every 1-2 ms). */
void encoder_poll(uint32_t now_ms);

/** @return Accumulated detent steps since last read (+CW, -CCW). */
int16_t encoder_take_delta(void);

/** @return Pending button event (cleared on read). */
enc_btn_event_t encoder_take_button(void);

#endif /* ENCODER_H */
