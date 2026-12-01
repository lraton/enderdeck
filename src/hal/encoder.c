#include "encoder.h"
#include "board_pins.h"

static uint8_t s_last_ab = 0;
static int8_t s_step_accum = 0;
static int16_t s_delta = 0;

static bool s_btn_down = false;
static bool s_long_fired = false;
static uint32_t s_btn_down_ms = 0;
static enc_btn_event_t s_btn_event = ENC_BTN_NONE;

static uint8_t read_ab(void)
{
    uint8_t a = (HAL_GPIO_ReadPin(ENC_A_PORT, ENC_A_PIN) == GPIO_PIN_RESET) ? 1U : 0U;
    uint8_t b = (HAL_GPIO_ReadPin(ENC_B_PORT, ENC_B_PIN) == GPIO_PIN_RESET) ? 2U : 0U;
    return (uint8_t)(a | b);
}

void encoder_init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};

    /* ENC_EN (PC6) driven LOW to enable onboard encoder */
    gpio.Pin   = ENC_EN_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(ENC_EN_PORT, &gpio);
    HAL_GPIO_WritePin(ENC_EN_PORT, ENC_EN_PIN, GPIO_PIN_RESET);

    /* ENCA (PA8), ENCB (PC9), BTN (PC8) input pull-up */
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;

    gpio.Pin = ENC_A_PIN;
    HAL_GPIO_Init(ENC_A_PORT, &gpio);

    gpio.Pin = ENC_B_PIN | ENC_BTN_PIN;
    HAL_GPIO_Init(ENC_B_PORT, &gpio);

    s_last_ab = read_ab();
}

void encoder_poll(uint32_t now_ms)
{
    /* Gray-code quadrature transition table */
    static const int8_t qem[16] = {
        0, -1,  1,  0,
        1,  0,  0, -1,
       -1,  0,  0,  1,
        0,  1, -1,  0
    };

    uint8_t ab = read_ab();
    if (ab != s_last_ab) {
        s_step_accum = (int8_t)(s_step_accum + qem[(s_last_ab << 2) | ab]);
        s_last_ab = ab;
        if (s_step_accum >= 4) {
            s_delta++;
            s_step_accum = 0;
        } else if (s_step_accum <= -4) {
            s_delta--;
            s_step_accum = 0;
        }
    }

    bool pressed = (HAL_GPIO_ReadPin(ENC_BTN_PORT, ENC_BTN_PIN) == GPIO_PIN_RESET);
    if (pressed && !s_btn_down) {
        s_btn_down = true;
        s_long_fired = false;
        s_btn_down_ms = now_ms;
    } else if (pressed && s_btn_down) {
        if (!s_long_fired && (now_ms - s_btn_down_ms) >= 650U) {
            s_long_fired = true;
            s_btn_event = ENC_BTN_LONG_PRESS;
        }
    } else if (!pressed && s_btn_down) {
        if (!s_long_fired && (now_ms - s_btn_down_ms) >= 30U) {
            s_btn_event = ENC_BTN_SHORT_PRESS;
        }
        s_btn_down = false;
    }
}

int16_t encoder_take_delta(void)
{
    int16_t d = s_delta;
    s_delta = 0;
    return d;
}

enc_btn_event_t encoder_take_button(void)
{
    enc_btn_event_t ev = s_btn_event;
    s_btn_event = ENC_BTN_NONE;
    return ev;
}
