#ifndef BUZZER_H
#define BUZZER_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    BUZZ_TOUCH = 0,
    BUZZ_ENCODER,
    BUZZ_ALERT,
    BUZZ_CONFIRM,
    BUZZ_DENY
} buzzer_ev_t;

void buzzer_init(void);
void buzzer_set_config(bool master, bool on_touch, bool on_encoder, bool on_alert);
void buzzer_play(buzzer_ev_t ev);
void buzzer_beep(uint16_t duration_ms);
void buzzer_update(uint32_t now_ms);

#endif /* BUZZER_H */
