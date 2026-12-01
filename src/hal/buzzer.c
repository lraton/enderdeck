#include "buzzer.h"
#include "board_pins.h"
#include <stdbool.h>

static bool s_active = false;
static uint32_t s_off_ms = 0;
static bool s_master = true;
static bool s_on_touch = true;
static bool s_on_encoder = true;
static bool s_on_alert = true;

void buzzer_init(void)
{
    __HAL_RCC_GPIOD_CLK_ENABLE();
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin   = BUZZER_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(BUZZER_PORT, &gpio);
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
}

void buzzer_set_config(bool master, bool on_touch, bool on_encoder, bool on_alert)
{
    s_master     = master;
    s_on_touch   = on_touch;
    s_on_encoder = on_encoder;
    s_on_alert   = on_alert;
}

void buzzer_play(buzzer_ev_t ev)
{
    if (!s_master) {
        return;
    }
    switch (ev) {
        case BUZZ_TOUCH:
            if (s_on_touch) { buzzer_beep(12U); }
            break;
        case BUZZ_ENCODER:
            if (s_on_encoder) { buzzer_beep(15U); }
            break;
        case BUZZ_ALERT:
            if (s_on_alert) { buzzer_beep(40U); }
            break;
        case BUZZ_CONFIRM:
            if (s_on_alert || s_on_touch) { buzzer_beep(22U); }
            break;
        case BUZZ_DENY:
            if (s_on_alert || s_on_touch) { buzzer_beep(48U); }
            break;
        default:
            break;
    }
}

void buzzer_beep(uint16_t duration_ms)
{
    if (duration_ms == 0U) {
        return;
    }
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_SET);
    s_active = true;
    s_off_ms = HAL_GetTick() + duration_ms;
}

void buzzer_update(uint32_t now_ms)
{
    if (s_active && (int32_t)(now_ms - s_off_ms) >= 0) {
        HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
        s_active = false;
    }
}
