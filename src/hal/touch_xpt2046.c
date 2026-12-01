#include "touch_xpt2046.h"
#include "board_pins.h"
#include "lcd_fsmc.h"
#include "buzzer.h"
#include <stdio.h>

/* Default approximate landscape calibration for TFT35 E3 V3.0 */
static touch_cal_t s_cal = {
    .ax = -0.130f,
    .bx =  0.000f,
    .cx = 505.0f,
    .ay =  0.000f,
    .by = -0.090f,
    .cy = 340.0f,
    .valid = 1U
};

static inline void touch_delay(void)
{
    for (volatile uint32_t i = 0; i < 16U; i++) {
        __NOP();
    }
}

static uint16_t xpt_xfer12(uint8_t cmd)
{
    HAL_GPIO_WritePin(TOUCH_CS_PORT, TOUCH_CS_PIN, GPIO_PIN_RESET);
    touch_delay();

    for (uint8_t i = 0; i < 8U; i++) {
        HAL_GPIO_WritePin(TOUCH_MOSI_PORT, TOUCH_MOSI_PIN,
                          (cmd & (0x80U >> i)) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        touch_delay();
        HAL_GPIO_WritePin(TOUCH_SCK_PORT, TOUCH_SCK_PIN, GPIO_PIN_SET);
        touch_delay();
        HAL_GPIO_WritePin(TOUCH_SCK_PORT, TOUCH_SCK_PIN, GPIO_PIN_RESET);
    }

    HAL_GPIO_WritePin(TOUCH_MOSI_PORT, TOUCH_MOSI_PIN, GPIO_PIN_RESET);
    touch_delay();

    uint16_t val = 0U;
    for (uint8_t i = 0; i < 12U; i++) {
        HAL_GPIO_WritePin(TOUCH_SCK_PORT, TOUCH_SCK_PIN, GPIO_PIN_SET);
        touch_delay();
        val <<= 1;
        if (HAL_GPIO_ReadPin(TOUCH_MISO_PORT, TOUCH_MISO_PIN) == GPIO_PIN_SET) {
            val |= 1U;
        }
        HAL_GPIO_WritePin(TOUCH_SCK_PORT, TOUCH_SCK_PIN, GPIO_PIN_RESET);
        touch_delay();
    }

    /* Extra 4 clocks to finish 16-bit frame */
    for (uint8_t i = 0; i < 4U; i++) {
        HAL_GPIO_WritePin(TOUCH_SCK_PORT, TOUCH_SCK_PIN, GPIO_PIN_SET);
        touch_delay();
        HAL_GPIO_WritePin(TOUCH_SCK_PORT, TOUCH_SCK_PIN, GPIO_PIN_RESET);
        touch_delay();
    }

    HAL_GPIO_WritePin(TOUCH_CS_PORT, TOUCH_CS_PIN, GPIO_PIN_SET);
    return val;
}

static uint16_t read_channel_median5(uint8_t cmd)
{
    uint16_t s[5];
    for (uint8_t i = 0; i < 5U; i++) {
        s[i] = xpt_xfer12(cmd);
    }
    /* Simple insertion sort on 5 elements */
    for (uint8_t i = 1; i < 5U; i++) {
        uint16_t key = s[i];
        int8_t j = (int8_t)(i - 1);
        while (j >= 0 && s[j] > key) {
            s[j + 1] = s[j];
            j--;
        }
        s[j + 1] = key;
    }
    return (uint16_t)((s[1] + s[2] + s[3]) / 3U);
}

void touch_init(void)
{
    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};

    /* CS (PE6), SCK (PE5), MOSI (PE3) outputs */
    gpio.Pin   = TOUCH_CS_PIN | TOUCH_SCK_PIN | TOUCH_MOSI_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOE, &gpio);

    HAL_GPIO_WritePin(TOUCH_CS_PORT, TOUCH_CS_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(TOUCH_SCK_PORT, TOUCH_SCK_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(TOUCH_MOSI_PORT, TOUCH_MOSI_PIN, GPIO_PIN_RESET);

    /* MISO (PE4) input */
    gpio.Pin  = TOUCH_MISO_PIN;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(TOUCH_MISO_PORT, &gpio);

    /* TPEN (PC13) active-low pen interrupt input */
    gpio.Pin  = TOUCH_PEN_PIN;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(TOUCH_PEN_PORT, &gpio);

    /* Dummy read to enable PENIRQ */
    (void)xpt_xfer12(0xD0U);
}

bool touch_is_pressed(void)
{
    return (HAL_GPIO_ReadPin(TOUCH_PEN_PORT, TOUCH_PEN_PIN) == GPIO_PIN_RESET);
}

bool touch_read_raw(uint16_t *raw_x, uint16_t *raw_y)
{
    if (!touch_is_pressed()) {
        return false;
    }

    uint16_t rx = read_channel_median5(0xD0U);
    uint16_t ry = read_channel_median5(0x90U);

    if (!touch_is_pressed()) {
        return false;
    }
    if (rx < 50U || rx > 4050U || ry < 50U || ry > 4050U) {
        return false;
    }

    if (raw_x != NULL) { *raw_x = rx; }
    if (raw_y != NULL) { *raw_y = ry; }
    return true;
}

bool touch_read_xy(int16_t *x, int16_t *y)
{
    uint16_t rx = 0U, ry = 0U;
    if (!touch_read_raw(&rx, &ry)) {
        return false;
    }

    int32_t sx = (int32_t)(s_cal.ax * (float)rx + s_cal.bx * (float)ry + s_cal.cx);
    int32_t sy = (int32_t)(s_cal.ay * (float)rx + s_cal.by * (float)ry + s_cal.cy);

    if (sx < 0) { sx = 0; }
    if (sx >= (int32_t)LCD_WIDTH) { sx = (int32_t)LCD_WIDTH - 1; }
    if (sy < 0) { sy = 0; }
    if (sy >= (int32_t)LCD_HEIGHT) { sy = (int32_t)LCD_HEIGHT - 1; }

    if (x != NULL) { *x = (int16_t)sx; }
    if (y != NULL) { *y = (int16_t)sy; }
    return true;
}

void touch_set_calibration(const touch_cal_t *cal)
{
    if (cal != NULL && cal->valid) {
        s_cal = *cal;
    }
}

void touch_get_calibration(touch_cal_t *cal)
{
    if (cal != NULL) {
        *cal = s_cal;
    }
}

static void draw_crosshair(uint16_t x, uint16_t y, uint16_t color)
{
    lcd_fill_rect((uint16_t)(x - 12U), y, 25U, 2U, color);
    lcd_fill_rect(x, (uint16_t)(y - 12U), 2U, 25U, color);
    lcd_draw_rect((uint16_t)(x - 6U), (uint16_t)(y - 6U), 13U, 13U, color);
}

bool touch_calibrate_interactive(void)
{
    const uint16_t pts[5][2] = {
        { 40U,  40U },
        { 440U, 40U },
        { 440U, 280U },
        { 40U,  280U },
        { 240U, 160U } /* 5th point: center verification & offset refinement */
    };
    uint16_t raw_x[5] = {0};
    uint16_t raw_y[5] = {0};

    lcd_fill_rect(0, 0, LCD_WIDTH, LCD_HEIGHT, COL_BG);
    lcd_draw_string(108U, 110U, "5-Point Touch Calibration", COL_TEXT, COL_BG, 1U);
    lcd_draw_string(116U, 130U, "Tap each crosshair cleanly", COL_MUTED, COL_BG, 1U);

    for (uint8_t i = 0; i < 5U; i++) {
        char msg[32];
        snprintf(msg, sizeof(msg), (i == 4U) ? "Point 5 / 5 (CENTER)" : "Point %u / 5", (unsigned)(i + 1U));
        lcd_fill_rect(140U, 186U, 200U, 20U, COL_BG);
        lcd_draw_string((i == 4U) ? 160U : 196U, 188U, msg, COL_CYAN, COL_BG, 1U);
        draw_crosshair(pts[i][0], pts[i][1], COL_CYAN);

        /* Wait for clean press */
        uint16_t rx = 0U, ry = 0U;
        while (!touch_read_raw(&rx, &ry)) {
            HAL_Delay(15);
        }
        HAL_Delay(40);
        (void)touch_read_raw(&rx, &ry);
        raw_x[i] = rx;
        raw_y[i] = ry;

        draw_crosshair(pts[i][0], pts[i][1], COL_EMERALD);
        buzzer_play(BUZZ_TOUCH);

        /* Wait for release */
        while (touch_is_pressed()) {
            buzzer_update(HAL_GetTick());
            HAL_Delay(15);
        }
        buzzer_update(HAL_GetTick());
        draw_crosshair(pts[i][0], pts[i][1], COL_BG);
        HAL_Delay(120);
    }

    /* 4-corner affine fit */
    float x_left  = 0.5f * ((float)raw_x[0] + (float)raw_x[3]);
    float x_right = 0.5f * ((float)raw_x[1] + (float)raw_x[2]);
    float y_top   = 0.5f * ((float)raw_y[0] + (float)raw_y[1]);
    float y_bot   = 0.5f * ((float)raw_y[2] + (float)raw_y[3]);

    float dx_raw = x_right - x_left;
    float dy_raw = y_bot - y_top;

    float dx_alt = 0.5f * ((float)raw_y[1] + (float)raw_y[2]) - 0.5f * ((float)raw_y[0] + (float)raw_y[3]);
    float dy_alt = 0.5f * ((float)raw_x[2] + (float)raw_x[3]) - 0.5f * ((float)raw_x[0] + (float)raw_x[1]);

    if ((dx_raw * dx_raw) + (dy_raw * dy_raw) >= (dx_alt * dx_alt) + (dy_alt * dy_alt)) {
        if (dx_raw > -50.0f && dx_raw < 50.0f) { return false; }
        if (dy_raw > -50.0f && dy_raw < 50.0f) { return false; }
        s_cal.ax = 400.0f / dx_raw;
        s_cal.bx = 0.0f;
        s_cal.cx = 40.0f - s_cal.ax * x_left;
        s_cal.ay = 0.0f;
        s_cal.by = 240.0f / dy_raw;
        s_cal.cy = 40.0f - s_cal.by * y_top;
    } else {
        if (dx_alt > -50.0f && dx_alt < 50.0f) { return false; }
        if (dy_alt > -50.0f && dy_alt < 50.0f) { return false; }
        float ry_l = 0.5f * ((float)raw_y[0] + (float)raw_y[3]);
        float rx_t = 0.5f * ((float)raw_x[0] + (float)raw_x[1]);
        s_cal.ax = 0.0f;
        s_cal.bx = 400.0f / dx_alt;
        s_cal.cx = 40.0f - s_cal.bx * ry_l;
        s_cal.ay = 240.0f / dy_alt;
        s_cal.by = 0.0f;
        s_cal.cy = 40.0f - s_cal.ay * rx_t;
    }

    /* Refine center offset using Point 5 (240, 160) */
    float pred_x = s_cal.ax * (float)raw_x[4] + s_cal.bx * (float)raw_y[4] + s_cal.cx;
    float pred_y = s_cal.ay * (float)raw_x[4] + s_cal.by * (float)raw_y[4] + s_cal.cy;
    float err_x  = 240.0f - pred_x;
    float err_y  = 160.0f - pred_y;
    s_cal.cx += 0.5f * err_x;
    s_cal.cy += 0.5f * err_y;

    s_cal.valid = 1U;
    char done_msg[40];
    snprintf(done_msg, sizeof(done_msg), "Saved! Center err: %d,%d px", (int)err_x, (int)err_y);
    lcd_fill_rect(80U, 150U, 320U, 60U, COL_BG);
    lcd_draw_string(120U, 156U, done_msg, COL_EMERALD, COL_BG, 1U);
    HAL_Delay(550);
    return true;
}
