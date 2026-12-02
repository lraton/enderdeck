#include "ui_phase2.h"
#include "lvgl.h"
#include "hal/lcd_fsmc.h"
#include "hal/buzzer.h"
#include <stdio.h>

#define UI_COL_BG       lv_color_hex(0x0B0E14)
#define UI_COL_CARD     lv_color_hex(0x151A24)
#define UI_COL_BORDER   lv_color_hex(0x263044)
#define UI_COL_TEXT     lv_color_hex(0xECF2F8)
#define UI_COL_MUTED    lv_color_hex(0x8B97AB)
#define UI_COL_CYAN     lv_color_hex(0x00E5FF)
#define UI_COL_EMERALD  lv_color_hex(0x10B981)
#define UI_COL_AMBER    lv_color_hex(0xF59E0B)
#define UI_COL_VIOLET   lv_color_hex(0x8B5CF6)
#define UI_COL_ROSE     lv_color_hex(0xF43F5E)

static lv_obj_t *s_lbl_uptime = NULL;
static lv_obj_t *s_lbl_touch_xy = NULL;
static lv_obj_t *s_arc_bright = NULL;
static lv_obj_t *s_lbl_bright_val = NULL;
static lv_obj_t *s_led_btns[LED_MODE_COUNT] = {NULL};

static lv_obj_t *s_osd_pill = NULL;
static lv_obj_t *s_osd_bar = NULL;
static lv_obj_t *s_osd_lbl = NULL;
static uint32_t  s_osd_hide_ms = 0U;

static uint8_t s_brightness = 80U;
static led_mode_t s_led_mode = LED_MODE_CYAN_BREATH;
static ui_cal_request_cb_t s_cal_cb = NULL;
static uint32_t s_last_sec = 0xFFFFFFFFUL;

static void style_card(lv_obj_t *obj)
{
    lv_obj_set_style_bg_color(obj, UI_COL_CARD, 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(obj, UI_COL_BORDER, 0);
    lv_obj_set_style_border_width(obj, 1, 0);
    lv_obj_set_style_radius(obj, 12, 0);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
}

static void refresh_led_buttons(void)
{
    static const uint32_t mode_cols[LED_MODE_COUNT] = {
        0x00E5FF, 0x8B5CF6, 0xF59E0B, 0x10B981
    };
    for (uint8_t i = 0; i < LED_MODE_COUNT; i++) {
        if (s_led_btns[i] == NULL) { continue; }
        bool active = ((led_mode_t)i == s_led_mode);
        lv_obj_set_style_border_color(s_led_btns[i],
                                      active ? lv_color_hex(mode_cols[i]) : UI_COL_BORDER, 0);
        lv_obj_set_style_border_width(s_led_btns[i], active ? 2 : 1, 0);
        lv_obj_set_style_bg_color(s_led_btns[i],
                                  active ? lv_color_hex(0x1E2636) : lv_color_hex(0x11151E), 0);
    }
}

static void arc_bright_cb(lv_event_t *e)
{
    lv_obj_t *arc = lv_event_get_target(e);
    int32_t val = lv_arc_get_value(arc);
    if (val < 10)  { val = 10; }
    if (val > 100) { val = 100; }
    s_brightness = (uint8_t)val;
    lcd_set_backlight(s_brightness);
    lv_label_set_text_fmt(s_lbl_bright_val, "%u%%", (unsigned)s_brightness);
}

static void led_btn_cb(lv_event_t *e)
{
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    if (idx < LED_MODE_COUNT) {
        s_led_mode = (led_mode_t)idx;
        led_set_mode(s_led_mode);
        refresh_led_buttons();
        buzzer_beep(15U);
    }
}

static void cal_btn_cb(lv_event_t *e)
{
    (void)e;
    buzzer_beep(20U);
    if (s_cal_cb != NULL) {
        s_cal_cb();
    }
}

static void chime_btn_cb(lv_event_t *e)
{
    (void)e;
    buzzer_beep(35U);
}

void ui_phase2_init(uint8_t initial_brightness,
                    led_mode_t initial_led_mode,
                    bool w25q_present,
                    ui_cal_request_cb_t on_calibrate)
{
    s_brightness = initial_brightness;
    s_led_mode   = initial_led_mode;
    s_cal_cb     = on_calibrate;

    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, UI_COL_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    /* 1. Persistent Top HUD (34 px) */
    lv_obj_t *hud = lv_obj_create(scr);
    lv_obj_set_pos(hud, 0, 0);
    lv_obj_set_size(hud, LCD_WIDTH, 34);
    lv_obj_set_style_bg_color(hud, UI_COL_CARD, 0);
    lv_obj_set_style_border_width(hud, 0, 0);
    lv_obj_set_style_radius(hud, 0, 0);
    lv_obj_set_style_pad_all(hud, 0, 0);
    lv_obj_clear_flag(hud, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *dot = lv_obj_create(hud);
    lv_obj_set_pos(dot, 12, 12);
    lv_obj_set_size(dot, 10, 10);
    lv_obj_set_style_bg_color(dot, UI_COL_EMERALD, 0);
    lv_obj_set_style_border_width(dot, 0, 0);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);

    lv_obj_t *lbl_title = lv_label_create(hud);
    lv_label_set_text(lbl_title, "EnderDeck");
    lv_obj_set_style_text_font(lbl_title, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(lbl_title, UI_COL_TEXT, 0);
    lv_obj_set_pos(lbl_title, 28, 7);

    lv_obj_t *lbl_rtos = lv_label_create(hud);
    lv_label_set_text_fmt(lbl_rtos, "RTOS 2T  |  W25Q: %s", w25q_present ? "OK" : "RAM");
    lv_obj_set_style_text_font(lbl_rtos, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(lbl_rtos, w25q_present ? UI_COL_CYAN : UI_COL_AMBER, 0);
    lv_obj_set_pos(lbl_rtos, 148, 10);

    s_lbl_uptime = lv_label_create(hud);
    lv_label_set_text(s_lbl_uptime, "00:00:00");
    lv_obj_set_style_text_font(s_lbl_uptime, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(s_lbl_uptime, UI_COL_CYAN, 0);
    lv_obj_set_pos(s_lbl_uptime, 404, 8);

    /* 2. Left Card: Brightness Arc & Encoder */
    lv_obj_t *card_left = lv_obj_create(scr);
    lv_obj_set_pos(card_left, 12, 44);
    lv_obj_set_size(card_left, 222, 206);
    style_card(card_left);
    lv_obj_set_style_pad_all(card_left, 0, 0);

    lv_obj_t *lbl_l_hdr = lv_label_create(card_left);
    lv_label_set_text(lbl_l_hdr, "BACKLIGHT & KNOB");
    lv_obj_set_style_text_font(lbl_l_hdr, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(lbl_l_hdr, UI_COL_MUTED, 0);
    lv_obj_set_pos(lbl_l_hdr, 14, 10);

    s_arc_bright = lv_arc_create(card_left);
    lv_obj_set_size(s_arc_bright, 136, 136);
    lv_obj_align(s_arc_bright, LV_ALIGN_CENTER, 0, 8);
    lv_arc_set_rotation(s_arc_bright, 135);
    lv_arc_set_bg_angles(s_arc_bright, 0, 270);
    lv_arc_set_range(s_arc_bright, 10, 100);
    lv_arc_set_value(s_arc_bright, s_brightness);
    lv_obj_set_style_arc_color(s_arc_bright, lv_color_hex(0x1E2636), LV_PART_MAIN);
    lv_obj_set_style_arc_color(s_arc_bright, UI_COL_CYAN, LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(s_arc_bright, 12, LV_PART_MAIN);
    lv_obj_set_style_arc_width(s_arc_bright, 12, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(s_arc_bright, UI_COL_TEXT, LV_PART_KNOB);
    lv_obj_add_event_cb(s_arc_bright, arc_bright_cb, LV_EVENT_VALUE_CHANGED, NULL);

    s_lbl_bright_val = lv_label_create(s_arc_bright);
    lv_label_set_text_fmt(s_lbl_bright_val, "%u%%", (unsigned)s_brightness);
    lv_obj_set_style_text_font(s_lbl_bright_val, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(s_lbl_bright_val, UI_COL_TEXT, 0);
    lv_obj_center(s_lbl_bright_val);

    lv_obj_t *lbl_l_hint = lv_label_create(card_left);
    lv_label_set_text(lbl_l_hint, "Drag arc or rotate knob");
    lv_obj_set_style_text_font(lbl_l_hint, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(lbl_l_hint, UI_COL_MUTED, 0);
    lv_obj_align(lbl_l_hint, LV_ALIGN_BOTTOM_MID, 0, -8);

    /* 3. Right Card: 4x WS2812B Knob RGB Modes */
    lv_obj_t *card_right = lv_obj_create(scr);
    lv_obj_set_pos(card_right, 246, 44);
    lv_obj_set_size(card_right, 222, 206);
    style_card(card_right);
    lv_obj_set_style_pad_all(card_right, 0, 0);

    lv_obj_t *lbl_r_hdr = lv_label_create(card_right);
    lv_label_set_text(lbl_r_hdr, "KNOB RGB HALO (PC7)");
    lv_obj_set_style_text_font(lbl_r_hdr, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(lbl_r_hdr, UI_COL_MUTED, 0);
    lv_obj_set_pos(lbl_r_hdr, 14, 10);

    static const char *mode_names[LED_MODE_COUNT] = {
        "Cyan Breath", "Agent Chase", "Amber Pulse", "Rainbow"
    };
    static const uint32_t dot_cols[LED_MODE_COUNT] = {
        0x00E5FF, 0x8B5CF6, 0xF59E0B, 0x10B981
    };

    for (uint8_t i = 0; i < LED_MODE_COUNT; i++) {
        lv_obj_t *btn = lv_btn_create(card_right);
        lv_obj_set_pos(btn, 12, (lv_coord_t)(32 + i * 41));
        lv_obj_set_size(btn, 198, 35);
        lv_obj_set_style_radius(btn, 8, 0);
        lv_obj_set_style_shadow_width(btn, 0, 0);
        lv_obj_add_event_cb(btn, led_btn_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)i);

        lv_obj_t *swatch = lv_obj_create(btn);
        lv_obj_set_size(swatch, 10, 10);
        lv_obj_align(swatch, LV_ALIGN_LEFT_MID, 2, 0);
        lv_obj_set_style_bg_color(swatch, lv_color_hex(dot_cols[i]), 0);
        lv_obj_set_style_border_width(swatch, 0, 0);
        lv_obj_set_style_radius(swatch, LV_RADIUS_CIRCLE, 0);

        lv_obj_t *lbl = lv_label_create(btn);
        lv_label_set_text(lbl, mode_names[i]);
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(lbl, UI_COL_TEXT, 0);
        lv_obj_align(lbl, LV_ALIGN_LEFT_MID, 22, 0);

        s_led_btns[i] = btn;
    }
    refresh_led_buttons();

    /* 4. Bottom Action Strip */
    lv_obj_t *bar_bot = lv_obj_create(scr);
    lv_obj_set_pos(bar_bot, 12, 260);
    lv_obj_set_size(bar_bot, 456, 48);
    style_card(bar_bot);
    lv_obj_set_style_pad_all(bar_bot, 0, 0);

    s_lbl_touch_xy = lv_label_create(bar_bot);
    lv_label_set_text(s_lbl_touch_xy, "Touch: ---, ---");
    lv_obj_set_style_text_font(s_lbl_touch_xy, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(s_lbl_touch_xy, UI_COL_MUTED, 0);
    lv_obj_align(s_lbl_touch_xy, LV_ALIGN_LEFT_MID, 14, 0);

    lv_obj_t *btn_cal = lv_btn_create(bar_bot);
    lv_obj_set_pos(btn_cal, 212, 7);
    lv_obj_set_size(btn_cal, 124, 34);
    lv_obj_set_style_bg_color(btn_cal, lv_color_hex(0x1E293B), 0);
    lv_obj_set_style_border_color(btn_cal, UI_COL_CYAN, 0);
    lv_obj_set_style_border_width(btn_cal, 1, 0);
    lv_obj_set_style_radius(btn_cal, 8, 0);
    lv_obj_add_event_cb(btn_cal, cal_btn_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *lbl_cal = lv_label_create(btn_cal);
    lv_label_set_text(lbl_cal, "Calibrate");
    lv_obj_set_style_text_font(lbl_cal, &lv_font_montserrat_14, 0);
    lv_obj_center(lbl_cal);

    lv_obj_t *btn_chime = lv_btn_create(bar_bot);
    lv_obj_set_pos(btn_chime, 346, 7);
    lv_obj_set_size(btn_chime, 98, 34);
    lv_obj_set_style_bg_color(btn_chime, lv_color_hex(0x1E293B), 0);
    lv_obj_set_style_border_color(btn_chime, UI_COL_VIOLET, 0);
    lv_obj_set_style_border_width(btn_chime, 1, 0);
    lv_obj_set_style_radius(btn_chime, 8, 0);
    lv_obj_add_event_cb(btn_chime, chime_btn_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *lbl_chime = lv_label_create(btn_chime);
    lv_label_set_text(lbl_chime, "Chime");
    lv_obj_set_style_text_font(lbl_chime, &lv_font_montserrat_14, 0);
    lv_obj_center(lbl_chime);

    /* 5. Floating Brightness OSD Pill (hidden until encoder rotates) */
    s_osd_pill = lv_obj_create(scr);
    lv_obj_set_size(s_osd_pill, 230, 56);
    lv_obj_align(s_osd_pill, LV_ALIGN_TOP_MID, 0, 44);
    lv_obj_set_style_bg_color(s_osd_pill, lv_color_hex(0x111622), 0);
    lv_obj_set_style_bg_opa(s_osd_pill, LV_OPA_90, 0);
    lv_obj_set_style_border_color(s_osd_pill, UI_COL_CYAN, 0);
    lv_obj_set_style_border_width(s_osd_pill, 2, 0);
    lv_obj_set_style_radius(s_osd_pill, 14, 0);
    lv_obj_clear_flag(s_osd_pill, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_osd_pill, LV_OBJ_FLAG_HIDDEN);

    s_osd_lbl = lv_label_create(s_osd_pill);
    lv_label_set_text(s_osd_lbl, "Backlight  80%");
    lv_obj_set_style_text_font(s_osd_lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(s_osd_lbl, UI_COL_TEXT, 0);
    lv_obj_align(s_osd_lbl, LV_ALIGN_TOP_MID, 0, -4);

    s_osd_bar = lv_bar_create(s_osd_pill);
    lv_obj_set_size(s_osd_bar, 196, 10);
    lv_obj_align(s_osd_bar, LV_ALIGN_BOTTOM_MID, 0, 2);
    lv_bar_set_range(s_osd_bar, 10, 100);
    lv_obj_set_style_bg_color(s_osd_bar, lv_color_hex(0x263044), LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_osd_bar, UI_COL_CYAN, LV_PART_INDICATOR);
}

void ui_phase2_set_brightness(uint8_t pct, bool show_osd)
{
    if (pct < 10U)  { pct = 10U; }
    if (pct > 100U) { pct = 100U; }
    s_brightness = pct;
    lcd_set_backlight(s_brightness);

    if (s_arc_bright != NULL) {
        lv_arc_set_value(s_arc_bright, s_brightness);
    }
    if (s_lbl_bright_val != NULL) {
        lv_label_set_text_fmt(s_lbl_bright_val, "%u%%", (unsigned)s_brightness);
    }
    if (show_osd && s_osd_pill != NULL) {
        lv_label_set_text_fmt(s_osd_lbl, "Backlight  %u%%", (unsigned)s_brightness);
        lv_bar_set_value(s_osd_bar, s_brightness, LV_ANIM_OFF);
        lv_obj_clear_flag(s_osd_pill, LV_OBJ_FLAG_HIDDEN);
        s_osd_hide_ms = lv_tick_get() + 1500U;
    }
}

void ui_phase2_set_led_mode(led_mode_t mode)
{
    if (mode < LED_MODE_COUNT) {
        s_led_mode = mode;
        led_set_mode(mode);
        refresh_led_buttons();
    }
}

void ui_phase2_set_touch_xy(bool pressed, int16_t x, int16_t y)
{
    if (s_lbl_touch_xy == NULL) { return; }
    if (pressed) {
        lv_label_set_text_fmt(s_lbl_touch_xy, "Touch: %3d, %3d", (int)x, (int)y);
        lv_obj_set_style_text_color(s_lbl_touch_xy, UI_COL_CYAN, 0);
    } else {
        lv_obj_set_style_text_color(s_lbl_touch_xy, UI_COL_MUTED, 0);
    }
}

void ui_phase2_tick(uint32_t now_ms)
{
    uint32_t sec = now_ms / 1000U;
    if (sec != s_last_sec && s_lbl_uptime != NULL) {
        s_last_sec = sec;
        uint32_t h = sec / 3600U;
        uint32_t m = (sec % 3600U) / 60U;
        uint32_t s = sec % 60U;
        lv_label_set_text_fmt(s_lbl_uptime, "%02lu:%02lu:%02lu",
                              (unsigned long)h, (unsigned long)m, (unsigned long)s);
    }

    if (s_osd_pill != NULL && !lv_obj_has_flag(s_osd_pill, LV_OBJ_FLAG_HIDDEN)) {
        if ((int32_t)(now_ms - s_osd_hide_ms) >= 0) {
            lv_obj_add_flag(s_osd_pill, LV_OBJ_FLAG_HIDDEN);
        }
    }
}
