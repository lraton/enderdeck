#include "stm32f2xx_hal.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "lvgl.h"

#include "board_pins.h"
#include "hal/lcd_fsmc.h"
#include "hal/led_ws2812.h"
#include "hal/encoder.h"
#include "hal/buzzer.h"
#include "hal/touch_xpt2046.h"
#include "hal/flash_w25q.h"
#include "hal/serial_link.h"
#include "app/app_state.h"
#include "app/storage_mgr.h"
#include "proto/protocol.h"
#include "ui/ui_app.h"

typedef enum {
    INPUT_EV_ENC_DELTA = 0,
    INPUT_EV_ENC_SHORT,
    INPUT_EV_ENC_LONG
} input_ev_type_t;

typedef struct {
    input_ev_type_t type;
    int16_t delta;
} input_ev_t;

static QueueHandle_t s_input_queue = NULL;

static lv_disp_draw_buf_t s_disp_buf;
static lv_color_t s_draw_buf_mem[LCD_WIDTH * 20U];
static lv_disp_drv_t s_disp_drv;
static lv_indev_drv_t s_indev_drv;

static device_cfg_t s_cfg;
static volatile bool s_cal_requested = false;
static volatile bool s_cfg_save_requested = false;
static volatile uint32_t s_last_activity_ms = 0U;
static bool s_is_dimmed = false;

static uint32_t calc_build_id(void)
{
    const char *s = __DATE__ " " __TIME__;
    uint32_t h = 2166136261UL;
    while (*s != '\0') {
        h ^= (uint8_t)(*s++);
        h *= 16777619UL;
    }
    return h;
}

static void SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState       = RCC_HSE_ON;
    osc.PLL.PLLState   = RCC_PLL_ON;
    osc.PLL.PLLSource  = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLM       = 8U;
    osc.PLL.PLLN       = 240U;
    osc.PLL.PLLP       = RCC_PLLP_DIV2;
    osc.PLL.PLLQ       = 5U;
    HAL_RCC_OscConfig(&osc);

    clk.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                         RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV4;
    clk.APB2CLKDivider = RCC_HCLK_DIV2;
    HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_3);
}

static void lvgl_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p)
{
    lcd_flush_pixels((uint16_t)area->x1, (uint16_t)area->y1,
                     (uint16_t)area->x2, (uint16_t)area->y2,
                     (const uint16_t *)color_p);
    lv_disp_flush_ready(drv);
}

static void lvgl_touch_read_cb(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    (void)drv;
    static int16_t last_x = 0;
    static int16_t last_y = 0;
    static bool    was_pressed = false;
    static uint8_t release_cnt = 0U;

    int16_t x = 0, y = 0;
    if (touch_read_xy(&x, &y)) {
        if (!was_pressed) {
            last_x = x;
            last_y = y;
            was_pressed = true;
        } else {
            int32_t dx = (int32_t)x - (int32_t)last_x;
            int32_t dy = (int32_t)y - (int32_t)last_y;
            if ((dx * dx + dy * dy) <= (80 * 80)) {
                last_x = (int16_t)((last_x + x * 2) / 3);
                last_y = (int16_t)((last_y + y * 2) / 3);
            }
        }
        release_cnt = 0U;
        data->state = LV_INDEV_STATE_PRESSED;
        s_last_activity_ms = HAL_GetTick();
        ui_app_on_touch(true, last_x, last_y);
    } else if (was_pressed && release_cnt == 0U) {
        release_cnt = 1U;
        data->state = LV_INDEV_STATE_PRESSED;
        ui_app_on_touch(true, last_x, last_y);
    } else {
        was_pressed = false;
        release_cnt = 0U;
        data->state = LV_INDEV_STATE_RELEASED;
        ui_app_on_touch(false, last_x, last_y);
    }
    data->point.x = last_x;
    data->point.y = last_y;
}

static void on_calibrate_req(void)
{
    s_cal_requested = true;
}

static void on_cfg_save_req(void)
{
    s_cfg_save_requested = true;
}

static void Task_Hardware(void *arg)
{
    (void)arg;
    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        uint32_t now = HAL_GetTick();
        encoder_poll(now);
        buzzer_update(now);
        led_update(now);

        int16_t delta = encoder_take_delta();
        if (delta != 0 && s_input_queue != NULL) {
            input_ev_t ev = { .type = INPUT_EV_ENC_DELTA, .delta = delta };
            (void)xQueueSend(s_input_queue, &ev, 0);
        }

        enc_btn_event_t btn = encoder_take_button();
        if (btn == ENC_BTN_SHORT_PRESS && s_input_queue != NULL) {
            input_ev_t ev = { .type = INPUT_EV_ENC_SHORT, .delta = 0 };
            (void)xQueueSend(s_input_queue, &ev, 0);
        } else if (btn == ENC_BTN_LONG_PRESS && s_input_queue != NULL) {
            input_ev_t ev = { .type = INPUT_EV_ENC_LONG, .delta = 0 };
            (void)xQueueSend(s_input_queue, &ev, 0);
        }

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(1));
    }
}

static void Task_Serial(void *arg)
{
    (void)arg;
    char line[256];
    uint32_t last_hello_ms = 0U;

    protocol_send_hello();

    for (;;) {
        uint32_t now = HAL_GetTick();
        while (serial_read_line(line, sizeof(line))) {
            protocol_process_line(line, now);
        }

        app_state_check_pc_timeout(now, 5000U);

        if ((now - last_hello_ms) >= 5000U) {
            last_hello_ms = now;
            protocol_send_hello();
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

static void Task_Storage(void *arg)
{
    (void)arg;
    vTaskDelay(pdMS_TO_TICKS(500));
    storage_mgr_init();

    for (;;) {
        storage_mgr_poll(HAL_GetTick());
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

static void Task_UI(void *arg)
{
    (void)arg;

    lv_init();
    lv_disp_draw_buf_init(&s_disp_buf, s_draw_buf_mem, NULL, LCD_WIDTH * 20U);

    lv_disp_drv_init(&s_disp_drv);
    s_disp_drv.hor_res  = LCD_WIDTH;
    s_disp_drv.ver_res  = LCD_HEIGHT;
    s_disp_drv.flush_cb = lvgl_flush_cb;
    s_disp_drv.draw_buf = &s_disp_buf;
    lv_disp_drv_register(&s_disp_drv);

    lv_indev_drv_init(&s_indev_drv);
    s_indev_drv.type            = LV_INDEV_TYPE_POINTER;
    s_indev_drv.read_cb         = lvgl_touch_read_cb;
    s_indev_drv.scroll_limit    = 18;
    s_indev_drv.long_press_time = 450;
    lv_indev_drv_register(&s_indev_drv);

    protocol_set_cfg_save_cb(on_cfg_save_req);
    protocol_set_cal_cb(on_calibrate_req);
    ui_app_init(on_calibrate_req, on_cfg_save_req);

    for (;;) {
        if (s_cal_requested) {
            s_cal_requested = false;
            if (touch_calibrate_interactive()) {
                touch_get_calibration(&s_cfg.touch_cal);
                (void)device_cfg_save(&s_cfg);
            }
            lv_obj_invalidate(lv_scr_act());
        }

        if (s_cfg_save_requested) {
            s_cfg_save_requested = false;
            static app_state_t save_st;
            app_state_snapshot(&save_st);
            s_cfg.brightness      = save_st.brightness;
            s_cfg.led_enabled     = save_st.led_enabled ? 1U : 0U;
            s_cfg.beep_master     = save_st.beep_master ? 1U : 0U;
            s_cfg.beep_touch      = save_st.beep_touch  ? 1U : 0U;
            s_cfg.beep_encoder    = save_st.beep_encoder ? 1U : 0U;
            s_cfg.beep_alert      = save_st.beep_alert  ? 1U : 0U;
            s_cfg.ui_style        = save_st.ui_style;
            s_cfg.dim_timeout_idx = save_st.dim_timeout_idx;
            s_cfg.baud_idx        = save_st.baud_idx;
            s_cfg.enc_mode        = save_st.enc_mode;
            s_cfg.start_mod       = save_st.start_mod;
            s_cfg.start_page      = save_st.start_page;
            (void)device_cfg_save(&s_cfg);
        }

        input_ev_t ev;
        while (xQueueReceive(s_input_queue, &ev, 0) == pdTRUE) {
            static app_state_t st;
            s_last_activity_ms = HAL_GetTick();
            app_state_snapshot(&st);

            if (ev.type == INPUT_EV_ENC_DELTA) {
                if (st.enc_mode == 0U) {
                    app_state_adjust_volume((int16_t)(ev.delta * 4));
                    app_state_snapshot(&st);
                    protocol_send_vol(st.volume, st.muted, st.mic_muted);
                    ui_app_show_osd("Master Volume", st.volume, st.muted);
                } else {
                    int16_t nb = (int16_t)st.brightness + (int16_t)(ev.delta * 5);
                    if (nb < 10)  { nb = 10; }
                    if (nb > 100) { nb = 100; }
                    app_state_set_brightness((uint8_t)nb);
                    lcd_set_backlight((uint8_t)nb);
                    s_cfg.brightness = (uint8_t)nb;
                    ui_app_show_osd("Backlight", (uint8_t)nb, false);
                }
            } else if (ev.type == INPUT_EV_ENC_SHORT) {
                app_state_toggle_mute();
                app_state_snapshot(&st);
                protocol_send_vol(st.volume, st.muted, st.mic_muted);
                ui_app_show_osd("Master Volume", st.volume, st.muted);
                buzzer_play(BUZZ_ENCODER);
            } else if (ev.type == INPUT_EV_ENC_LONG) {
                app_state_toggle_enc_mode();
                app_state_snapshot(&st);
                ui_app_show_osd((st.enc_mode == 0U) ? "Knob: Volume" : "Knob: Backlight",
                                (st.enc_mode == 0U) ? st.volume : st.brightness, false);
                buzzer_play(BUZZ_ENCODER);
            }
        }

        uint32_t now_ui = HAL_GetTick();
        static const uint32_t dim_ms_tbl[4] = { 0UL, 60000UL, 180000UL, 300000UL };
        uint32_t dim_limit = dim_ms_tbl[s_cfg.dim_timeout_idx & 3U];
        if (dim_limit > 0UL && (now_ui - s_last_activity_ms) >= dim_limit) {
            if (!s_is_dimmed) {
                s_is_dimmed = true;
                lcd_set_backlight(15U);
            }
        } else if (s_is_dimmed) {
            s_is_dimmed = false;
            lcd_set_backlight(s_cfg.brightness);
        }

        ui_app_tick(now_ui);
        lv_timer_handler();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

int main(void)
{
    SCB->VTOR = 0x08008000UL;

    HAL_Init();
    SystemClock_Config();

    buzzer_init();
    led_init();
    encoder_init();
    lcd_init();
    touch_init();
    (void)flash_w25q_init();

    s_cfg.brightness      = 80U;
    s_cfg.led_mode        = (uint8_t)LED_MODE_CYAN_BREATH;
    s_cfg.led_enabled     = 1U;
    s_cfg.beep_master     = 1U;
    s_cfg.beep_touch      = 1U;
    s_cfg.beep_encoder    = 1U;
    s_cfg.beep_alert      = 1U;
    s_cfg.ui_style        = 0U;
    s_cfg.dim_timeout_idx = 0U;
    s_cfg.baud_idx        = 0U;
    s_cfg.enc_mode        = 0U;
    s_cfg.start_mod       = 0U;
    s_cfg.start_page      = 0U;
    s_cfg.fw_build_id     = 0U;
    touch_get_calibration(&s_cfg.touch_cal);

    uint32_t build_id = calc_build_id();
    bool cfg_ok = device_cfg_load(&s_cfg);
    bool enc_held = (HAL_GPIO_ReadPin(ENC_BTN_PORT, ENC_BTN_PIN) == GPIO_PIN_RESET);

    serial_init((s_cfg.baud_idx == 1U) ? 230400UL : 115200UL);
    lcd_set_backlight(s_cfg.brightness);

    if (!cfg_ok || s_cfg.fw_build_id != build_id || !s_cfg.touch_cal.valid || enc_held) {
        if (touch_calibrate_interactive()) {
            touch_get_calibration(&s_cfg.touch_cal);
            s_cfg.fw_build_id = build_id;
            (void)device_cfg_save(&s_cfg);
        }
    } else {
        touch_set_calibration(&s_cfg.touch_cal);
    }

    lcd_fill_rect(0, 0, LCD_WIDTH, LCD_HEIGHT, COL_BG);

    buzzer_set_config(s_cfg.beep_master != 0U, s_cfg.beep_touch != 0U,
                      s_cfg.beep_encoder != 0U, s_cfg.beep_alert != 0U);
    led_set_enabled(s_cfg.led_enabled != 0U);

    app_state_init(s_cfg.brightness);
    {
        static deck_btn_t s_boot_deck[DECK_PAGES][DECK_BTNS_PAGE];
        if (deck_cfg_load(s_boot_deck, NULL)) {
            app_state_load_deck(s_boot_deck);
        }
    }
    serial_init_rtos();
    app_state_set_device_settings(s_cfg.led_enabled != 0U, 0U,
                                  s_cfg.beep_master != 0U, s_cfg.beep_touch != 0U,
                                  s_cfg.beep_encoder != 0U, s_cfg.beep_alert != 0U);
    app_state_set_appearance_and_power(s_cfg.ui_style, s_cfg.dim_timeout_idx, s_cfg.baud_idx);
    app_state_set_start_mod(s_cfg.start_mod);
    app_state_set_start_page(s_cfg.start_page);
    if (s_cfg.enc_mode != 0U) { app_state_toggle_enc_mode(); }
    s_last_activity_ms = HAL_GetTick();
    buzzer_play(BUZZ_CONFIRM);

    s_input_queue = xQueueCreate(16, sizeof(input_ev_t));
    BaseType_t ok = pdPASS;
    ok &= xTaskCreate(Task_Hardware, "HW",   512,  NULL, 3, NULL);
    ok &= xTaskCreate(Task_Serial,   "SER",  512,  NULL, 3, NULL);
    ok &= xTaskCreate(Task_UI,       "UI",   1536, NULL, 2, NULL);
    ok &= xTaskCreate(Task_Storage,  "STOR", 640,  NULL, 1, NULL);

    if (ok != pdPASS || s_input_queue == NULL) {
        lcd_draw_string(140U, 180U, "RTOS Heap OOM!", COL_ROSE, COL_BG, 1U);
        while (1) {}
    }

    vTaskStartScheduler();

    while (1) {}
}
