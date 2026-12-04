#include "led_ws2812.h"
#include "board_pins.h"
#include <stdbool.h>

/* Exact 1:1 BigTreeTech Knob_LED.c timing on PC7 + TIM6 @ 60 MHz:
 * cycle = 74 (1.25 us), T0H = 10 ticks, T1H = 64 ticks, direct GPIOC->BSRR
 */
static uint8_t  s_grb[KNOB_LED_NUM][3];
static led_mode_t s_mode = LED_MODE_CYAN_BREATH;
static uint8_t  s_solid_rgb[3] = {0, 229, 255};
static uint8_t  s_brightness = 100U;
static bool     s_enabled = true;
static uint8_t  s_test_override = 0U; /* 0=Auto, 1=Red, 2=Green, 3=Blue, 4=Off */
static uint32_t s_last_ms = 0U;

static bool     s_flash_active = false;
static uint8_t  s_flash_rgb[3] = {0, 0, 0};
static uint32_t s_flash_until_ms = 0U;

void led_dma_irq_handler(void)
{
    /* Unused in BTT TIM6 mode */
}

static void ws2812_send_frame(void)
{
    /* TIM6 @ 60 MHz (16.67 ns/tick):
     * cycle = 74 -> 1.25 us (800 kHz)
     * T0H = 20 ticks (~350 ns), T1H = 44 ticks (~750 ns) */
    const uint16_t cycle    = 74U;
    const uint16_t code_0_h = 20U;
    const uint16_t code_1_h = 44U;

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    TIM6->ARR = cycle;
    TIM6->EGR = TIM_EGR_UG;
    TIM6->SR  = 0U;
    TIM6->CR1 |= TIM_CR1_CEN;

    for (uint8_t led = 0; led < KNOB_LED_NUM; led++) {
        uint32_t color = ((uint32_t)s_grb[led][0] << 16) |
                         ((uint32_t)s_grb[led][1] << 8)  |
                         ((uint32_t)s_grb[led][2]);

        for (int8_t bit = 23; bit >= 0; bit--) {
            TIM6->CNT = 0U;
            KNOB_LED_PORT->BSRR = KNOB_LED_PIN;
            if (color & (1UL << (uint8_t)bit)) {
                while (TIM6->CNT < code_1_h) {}
            } else {
                while (TIM6->CNT < code_0_h) {}
            }
            KNOB_LED_PORT->BSRR = (uint32_t)KNOB_LED_PIN << 16;
            while ((TIM6->SR & TIM_SR_UIF) == 0U) {}
            TIM6->SR = 0U;
        }
    }

    TIM6->CR1 &= ~TIM_CR1_CEN;
    KNOB_LED_PORT->BSRR = (uint32_t)KNOB_LED_PIN << 16;
    __set_PRIMASK(primask);
}

static void set_rgb(uint8_t idx, uint8_t r, uint8_t g, uint8_t b)
{
    if (idx < KNOB_LED_NUM) {
        s_grb[idx][0] = (uint8_t)(((uint16_t)g * s_brightness) / 100U);
        s_grb[idx][1] = (uint8_t)(((uint16_t)r * s_brightness) / 100U);
        s_grb[idx][2] = (uint8_t)(((uint16_t)b * s_brightness) / 100U);
    }
}

static void fill_solid_now(uint8_t r, uint8_t g, uint8_t b)
{
    for (uint8_t i = 0; i < KNOB_LED_NUM; i++) {
        set_rgb(i, r, g, b);
    }
    ws2812_send_frame();
}

static uint8_t tri_wave(uint8_t phase)
{
    return (phase < 128U) ? (uint8_t)(phase * 2U) : (uint8_t)((255U - phase) * 2U);
}

static void hue_to_rgb(uint8_t hue, uint8_t *r, uint8_t *g, uint8_t *b)
{
    uint8_t region = hue / 43U;
    uint8_t rem = (uint8_t)((hue - (region * 43U)) * 6U);
    uint8_t q = (uint8_t)(255U - rem);
    switch (region) {
        case 0:  *r = 255; *g = rem; *b = 0;   break;
        case 1:  *r = q;   *g = 255; *b = 0;   break;
        case 2:  *r = 0;   *g = 255; *b = rem; break;
        case 3:  *r = 0;   *g = q;   *b = 255; break;
        case 4:  *r = rem; *g = 0;   *b = 255; break;
        default: *r = 255; *g = 0;   *b = q;   break;
    }
}

void led_init(void)
{
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_TIM6_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};
    gpio.Pin   = KNOB_LED_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(KNOB_LED_PORT, &gpio);
    HAL_GPIO_WritePin(KNOB_LED_PORT, KNOB_LED_PIN, GPIO_PIN_RESET);

    TIM6->CR1 = 0U;
    TIM6->PSC = 0U;
    TIM6->CNT = 0U;
    TIM6->SR  = 0U;

    HAL_Delay(2);
    fill_solid_now(160U, 0U, 0U);
    HAL_Delay(120);
    fill_solid_now(0U, 160U, 0U);
    HAL_Delay(120);
    fill_solid_now(0U, 0U, 160U);
    HAL_Delay(120);

    s_last_ms = 0U;
    led_update(HAL_GetTick());
}

void led_set_mode(led_mode_t mode) { s_mode = mode; }
led_mode_t led_get_mode(void) { return s_mode; }

const char *led_get_mode_name(led_mode_t mode)
{
    switch (mode) {
        case LED_MODE_CYAN_BREATH: return "Cyan Breath";
        case LED_MODE_AGENT_CHASE: return "Agent Chase";
        case LED_MODE_AMBER_ALERT: return "Amber Pulse";
        case LED_MODE_RAINBOW:     return "Rainbow";
        case LED_MODE_SOLID:       return "Solid";
        default:                   return "Unknown";
    }
}

void led_set_enabled(bool enabled) { s_enabled = enabled; }
void led_set_test_override(uint8_t test_mode) { s_test_override = (test_mode > 4U) ? 0U : test_mode; }

void led_set_solid(uint8_t r, uint8_t g, uint8_t b)
{
    s_solid_rgb[0] = r;
    s_solid_rgb[1] = g;
    s_solid_rgb[2] = b;
    s_mode = LED_MODE_SOLID;
}

void led_set_brightness(uint8_t pct)
{
    s_brightness = (pct > 100U) ? 100U : pct;
}

void led_flash_feedback(uint8_t r, uint8_t g, uint8_t b, uint16_t duration_ms)
{
    s_flash_rgb[0]   = r;
    s_flash_rgb[1]   = g;
    s_flash_rgb[2]   = b;
    s_flash_until_ms = HAL_GetTick() + duration_ms;
    s_flash_active   = true;
}

void led_update(uint32_t now_ms)
{
    if ((now_ms - s_last_ms) < 20U) {
        return;
    }
    s_last_ms = now_ms;

    if (!s_enabled || s_test_override == 4U) {
        fill_solid_now(0, 0, 0);
        return;
    }

    if (s_test_override == 1U) {
        fill_solid_now(180, 0, 0);
        return;
    } else if (s_test_override == 2U) {
        fill_solid_now(0, 180, 0);
        return;
    } else if (s_test_override == 3U) {
        fill_solid_now(0, 0, 180);
        return;
    }

    if (s_flash_active) {
        if ((int32_t)(now_ms - s_flash_until_ms) < 0) {
            fill_solid_now(s_flash_rgb[0], s_flash_rgb[1], s_flash_rgb[2]);
            return;
        }
        s_flash_active = false;
    }

    uint8_t phase = (uint8_t)((now_ms / 12U) & 0xFFU);

    switch (s_mode) {
        case LED_MODE_CYAN_BREATH: {
            uint8_t v = (uint8_t)(24U + (tri_wave(phase) * 140U) / 255U);
            for (uint8_t i = 0; i < KNOB_LED_NUM; i++) {
                set_rgb(i, 0, (uint8_t)((v * 229U) / 255U), v);
            }
            break;
        }
        case LED_MODE_AGENT_CHASE: {
            uint8_t active = (uint8_t)((now_ms / 150U) % KNOB_LED_NUM);
            for (uint8_t i = 0; i < KNOB_LED_NUM; i++) {
                if (i == active) {
                    set_rgb(i, 139, 92, 246);
                } else {
                    set_rgb(i, 0, 36, 48);
                }
            }
            break;
        }
        case LED_MODE_AMBER_ALERT: {
            uint8_t v = (uint8_t)(30U + (tri_wave((uint8_t)((now_ms / 4U) & 0xFFU)) * 220U) / 255U);
            for (uint8_t i = 0; i < KNOB_LED_NUM; i++) {
                set_rgb(i, v, (uint8_t)((v * 140U) / 255U), 0);
            }
            break;
        }
        case LED_MODE_RAINBOW: {
            for (uint8_t i = 0; i < KNOB_LED_NUM; i++) {
                uint8_t r, g, b;
                hue_to_rgb((uint8_t)(phase + i * 64U), &r, &g, &b);
                set_rgb(i, (uint8_t)(r / 2U), (uint8_t)(g / 2U), (uint8_t)(b / 2U));
            }
            break;
        }
        case LED_MODE_SOLID:
        default: {
            for (uint8_t i = 0; i < KNOB_LED_NUM; i++) {
                set_rgb(i, s_solid_rgb[0], s_solid_rgb[1], s_solid_rgb[2]);
            }
            break;
        }
    }

    ws2812_send_frame();
}
