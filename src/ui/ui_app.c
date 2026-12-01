#include "ui_app.h"
#include "font_neofetch_8.h"
#include "lvgl.h"
#include "app/app_state.h"
#include "app/storage_mgr.h"
#include "proto/protocol.h"
#include "hal/lcd_fsmc.h"
#include "hal/led_ws2812.h"
#include "hal/buzzer.h"
#include "hal/serial_link.h"
#include <stdio.h>
#include <string.h>

#define C_BG      lv_color_hex(0x090C12)
#define C_TERM    lv_color_hex(0x0D1117)
#define C_CARD    lv_color_hex(0x111622)
#define C_CARD2   lv_color_hex(0x182030)
#define C_PRESS   lv_color_hex(0x232E44)
#define C_BORDER  lv_color_hex(0x253047)
#define C_TEXT    lv_color_hex(0xECF2F8)
#define C_MUTED   lv_color_hex(0x8B97AB)
#define C_CYAN    lv_color_hex(0x00E5FF)
#define C_EMERALD lv_color_hex(0x10B981)
#define C_AMBER   lv_color_hex(0xF59E0B)
#define C_ROSE    lv_color_hex(0xF43F5E)
#define C_VIOLET  lv_color_hex(0x8B5CF6)

typedef enum {
    TAB_HOME = 0,
    TAB_DECK,
    TAB_AGENTS,
    TAB_QUICK,
    TAB_COUNT
} ui_tab_t;

static ui_tab_t s_tab = TAB_HOME;
static uint8_t  s_deck_page = 0U;
static uint8_t  s_agent_page = 0U;
static uint8_t  s_quick_sub = 0U; /* 0 = Controls, 1 = Device, 2 = Storage */
static uint8_t  s_stor_drive = 0U; /* 0 = SD (0:), 1 = USB (1:) */
static uint32_t s_last_rev = 0U;
static uint32_t s_last_sec = 0xFFFFFFFFUL;
static uint32_t s_last_notify_seq = 0U;
static uint32_t s_toast_hide_ms = 0U;
static uint32_t s_osd_hide_ms = 0U;

static ui_cal_cb_t      s_cal_cb = NULL;
static ui_cfg_save_cb_t s_cfg_save_cb = NULL;
static char             s_banner_agent_id[16] = {0};
static app_state_t      s_ui_snap;
static lv_style_t       s_st_card;
static lv_style_t       s_st_btn;
static lv_style_t       s_st_btn_pr;

/* Persistent HUD + Dock */
static lv_obj_t *s_hud_mode = NULL;
static lv_obj_t *s_hud_sys = NULL;
static lv_obj_t *s_hud_sd = NULL;
static lv_obj_t *s_hud_usb = NULL;
static lv_obj_t *s_hud_agent_pill = NULL;
static lv_obj_t *s_hud_agent_lbl = NULL;
static lv_obj_t *s_hud_vol = NULL;
static lv_obj_t *s_dock_btns[TAB_COUNT] = {NULL};
static lv_obj_t *s_dock_bars[TAB_COUNT] = {NULL};
static lv_obj_t *s_pages[TAB_COUNT] = {NULL};

/* Page 0: Home Split */
static lv_obj_t *s_home_bars[4] = {NULL};
static lv_obj_t *s_home_vals[4] = {NULL};
static lv_obj_t *s_home_qbtns[4] = {NULL};
static lv_obj_t *s_home_qlbls[4] = {NULL};
static lv_obj_t *s_home_agent_lbl = NULL;

/* Page 1: Deck 4x2 */
static lv_obj_t *s_deck_btns[DECK_BTNS_PAGE] = {NULL};
static lv_obj_t *s_deck_bars[DECK_BTNS_PAGE] = {NULL};
static lv_obj_t *s_deck_lbls[DECK_BTNS_PAGE] = {NULL};
static lv_obj_t *s_deck_page_lbl = NULL;

/* Page 2: Full-Page Neofetch Agent Viewer */
static lv_obj_t *s_ag_pager_lbl = NULL;
static lv_obj_t *s_ag_term_card = NULL;
static lv_obj_t *s_ag_ascii = NULL;
static lv_obj_t *s_ag_brand = NULL;
static lv_obj_t *s_ag_info_card = NULL;
static lv_obj_t *s_ag_title = NULL;
static lv_obj_t *s_ag_badge = NULL;
static lv_obj_t *s_ag_badge_lbl = NULL;
static lv_obj_t *s_ag_meta = NULL;
static lv_obj_t *s_ag_msg = NULL;
static lv_obj_t *s_ag_btn_ok = NULL;
static lv_obj_t *s_ag_btn_no = NULL;

/* Page 3: Quick Controls, Device Settings & Storage */
static lv_obj_t *s_q_sub_btns[3] = {NULL};
static lv_obj_t *s_q_sub_views[3] = {NULL};
static lv_obj_t *s_q_vol_sld = NULL;
static lv_obj_t *s_q_vol_lbl = NULL;
static lv_obj_t *s_q_bl_sld = NULL;
static lv_obj_t *s_q_bl_lbl = NULL;
static lv_obj_t *s_q_mute_btn = NULL;
static lv_obj_t *s_q_mic_btn = NULL;
static lv_obj_t *s_q_play_lbl = NULL;
static lv_obj_t *s_q_knob_lbl = NULL;
static lv_obj_t *s_q_notif_lbl = NULL;

/* Device Settings widgets */
static lv_obj_t *s_dev_sw_bmaster  = NULL;
static lv_obj_t *s_dev_sw_btouch   = NULL;
static lv_obj_t *s_dev_sw_benc     = NULL;
static lv_obj_t *s_dev_sw_balert   = NULL;
static lv_obj_t *s_dev_style_lbl   = NULL;
static lv_obj_t *s_dev_dim_lbl     = NULL;
static lv_obj_t *s_dev_baud_lbl    = NULL;

/* Storage Browser widgets */
static lv_obj_t *s_stor_drv_btns[2] = {NULL};
static lv_obj_t *s_stor_status_lbl  = NULL;
static lv_obj_t *s_stor_list_lbl    = NULL;

/* Layer 3: Non-blocking Overlays */
static lv_obj_t *s_ov_banner = NULL;
static lv_obj_t *s_ov_banner_title = NULL;
static lv_obj_t *s_ov_banner_msg = NULL;
static lv_obj_t *s_ov_osd = NULL;
static lv_obj_t *s_ov_osd_lbl = NULL;
static lv_obj_t *s_ov_osd_bar = NULL;
static lv_obj_t *s_ov_toast = NULL;
static lv_obj_t *s_ov_toast_lbl = NULL;

static const char *s_ascii_antigravity =
    "#4285F4       ████      #\n"
    "#4285F4      ██████     #\n"
    "#EA4335     ███  ███    #\n"
    "#EA4335    ███    ███   #\n"
    "#FBBC05   ███      ███  #\n"
    "#FBBC05  ████      ████ #\n"
    "#34A853 ████        ████#\n"
    "#34A853 ████        ████#";

static const char *s_ascii_claude =
    "#D97757   ████████████  #\n"
    "#D97757 ████  ████  ████#\n"
    "#D97757 ████████████████#\n"
    "#D97757   ████████████  #\n"
    "#D97757   ██ ██  ██ ██  #";

static const char *s_ascii_codex =
    "#10B981       ,d8888b,      #\n"
    "#10B981     ,d88P\"\"Y88b,    #\n"
    "#10B981   ,d88P'    `Y88b,  #\n"
    "#ECF2F8  d88P' ,d88b, `Y88b #\n"
    "#ECF2F8 888'  d88\"\"88b  `888#\n"
    "#ECF2F8 888  888'  `888  888#\n"
    "#ECF2F8 888  888 db 888  888#\n"
    "#ECF2F8 888  888,  ,888  888#\n"
    "#10B981 888,  Y88,,88P  ,888#\n"
    "#10B981  Y88b, `Y88P' ,d88P #\n"
    "#10B981   `Y88b,    ,d88P'  #\n"
    "#10B981     `Y88b,,d88P'    #\n"
    "#10B981       `Y8888P'      #";

static const char *s_ascii_copilot =
    "#8B5CF6   ▄▄████████▄▄   #\n"
    "#8B5CF6 ▄███▀      ▀███▄ #\n"
    "#58A6FF ▐███  ▀  ▀  ███▌ #\n"
    "#58A6FF ▐███  ▄  ▄  ███▌ #\n"
    "#8B5CF6 ▀███▄      ▄███▀ #\n"
    "#8B5CF6   ▀▀████████▀▀   #";

static const char *s_ascii_generic =
    "#8B97AB   .----.   #\n"
    "#8B97AB  / o  o \\  #\n"
    "#8B97AB |   __   | #\n"
    "#8B97AB  \\______/  #\n"
    "#8B97AB  /|    |\\  #\n"
    "#8B97AB   |____|   #";

static void init_shared_styles(void)
{
    lv_style_init(&s_st_card);
    lv_style_set_bg_color(&s_st_card, C_CARD);
    lv_style_set_bg_opa(&s_st_card, LV_OPA_COVER);
    lv_style_set_border_color(&s_st_card, C_BORDER);
    lv_style_set_border_width(&s_st_card, 1);
    lv_style_set_pad_all(&s_st_card, 0);

    lv_style_init(&s_st_btn);
    lv_style_set_border_width(&s_st_btn, 1);
    lv_style_set_radius(&s_st_btn, 10);
    lv_style_set_shadow_width(&s_st_btn, 0);

    lv_style_init(&s_st_btn_pr);
    lv_style_set_bg_color(&s_st_btn_pr, C_PRESS);
    lv_style_set_border_color(&s_st_btn_pr, C_CYAN);
    lv_style_set_border_width(&s_st_btn_pr, 2);
}

static void apply_ui_style(uint8_t style)
{
    if (style == 1U) {
        /* Flat style */
        lv_style_set_bg_color(&s_st_card, lv_color_hex(0x131823));
        lv_style_set_bg_opa(&s_st_card, LV_OPA_COVER);
        lv_style_set_border_color(&s_st_card, lv_color_hex(0x1F293D));
        lv_style_set_border_width(&s_st_card, 1);
        lv_style_set_radius(&s_st_btn, 4);
    } else if (style == 2U) {
        /* Minimal style (Content Only) */
        lv_style_set_bg_color(&s_st_card, C_BG);
        lv_style_set_bg_opa(&s_st_card, LV_OPA_TRANSP);
        lv_style_set_border_width(&s_st_card, 0);
        lv_style_set_radius(&s_st_btn, 2);
    } else {
        /* Rounded style */
        lv_style_set_bg_color(&s_st_card, C_CARD);
        lv_style_set_bg_opa(&s_st_card, LV_OPA_COVER);
        lv_style_set_border_color(&s_st_card, C_BORDER);
        lv_style_set_border_width(&s_st_card, 1);
        lv_style_set_radius(&s_st_btn, 10);
    }
    lv_obj_report_style_change(&s_st_card);
    lv_obj_report_style_change(&s_st_btn);
}

static void style_card(lv_obj_t *o, uint8_t radius)
{
    lv_obj_add_style(o, &s_st_card, 0);
    lv_obj_set_style_radius(o, radius, 0);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
}

static lv_obj_t *make_btn(lv_obj_t *parent, int16_t x, int16_t y, int16_t w, int16_t h,
                          lv_color_t bg, lv_color_t border, const char *txt,
                          lv_event_cb_t cb, void *user)
{
    lv_obj_t *b = lv_btn_create(parent);
    lv_obj_add_style(b, &s_st_btn, 0);
    lv_obj_add_style(b, &s_st_btn_pr, LV_STATE_PRESSED);
    lv_obj_set_pos(b, x, y);
    lv_obj_set_size(b, w, h);
    lv_obj_set_style_bg_color(b, bg, 0);
    lv_obj_set_style_border_color(b, border, 0);
    if (cb != NULL) {
        lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, user);
    }
    if (txt != NULL) {
        lv_obj_t *l = lv_label_create(b);
        lv_label_set_text(l, txt);
        lv_obj_set_style_text_font(l, &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(l, C_TEXT, 0);
        lv_obj_center(l);
    }
    return b;
}

static void switch_tab(ui_tab_t tab)
{
    s_tab = tab;
    for (uint8_t i = 0; i < TAB_COUNT; i++) {
        if ((ui_tab_t)i == tab) {
            lv_obj_clear_flag(s_pages[i], LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_style_bg_color(s_dock_btns[i], C_CARD2, 0);
            lv_obj_set_style_border_color(s_dock_btns[i], C_CYAN, 0);
            lv_obj_set_style_border_width(s_dock_btns[i], 1, 0);
            lv_obj_set_style_bg_opa(s_dock_bars[i], LV_OPA_COVER, 0);
        } else {
            lv_obj_add_flag(s_pages[i], LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_style_bg_color(s_dock_btns[i], C_CARD, 0);
            lv_obj_set_style_border_color(s_dock_btns[i], C_BORDER, 0);
            lv_obj_set_style_border_width(s_dock_btns[i], 1, 0);
            lv_obj_set_style_bg_opa(s_dock_bars[i], LV_OPA_TRANSP, 0);
        }
    }
}

static void switch_quick_sub(uint8_t sub)
{
    s_quick_sub = (sub > 2U) ? 0U : sub;
    for (uint8_t i = 0; i < 3U; i++) {
        if (i == s_quick_sub) {
            lv_obj_clear_flag(s_q_sub_views[i], LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_style_bg_color(s_q_sub_btns[i], C_CARD2, 0);
            lv_obj_set_style_border_color(s_q_sub_btns[i], C_CYAN, 0);
        } else {
            lv_obj_add_flag(s_q_sub_views[i], LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_style_bg_color(s_q_sub_btns[i], C_CARD, 0);
            lv_obj_set_style_border_color(s_q_sub_btns[i], C_BORDER, 0);
        }
    }
}

static void dock_cb(lv_event_t *e)
{
    uint32_t t = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    if (t < TAB_COUNT) {
        buzzer_play(BUZZ_TOUCH);
        switch_tab((ui_tab_t)t);
    }
}

static void hud_agent_cb(lv_event_t *e)
{
    (void)e;
    buzzer_play(BUZZ_TOUCH);
    switch_tab(TAB_AGENTS);
}

static void hud_vol_cb(lv_event_t *e)
{
    (void)e;
    buzzer_play(BUZZ_TOUCH);
    switch_tab(TAB_QUICK);
}

static void trigger_deck_btn(uint8_t page, uint8_t idx)
{
    app_state_snapshot(&s_ui_snap);
    if (page >= DECK_PAGES || idx >= DECK_BTNS_PAGE) { return; }
    buzzer_play(BUZZ_TOUCH);
    protocol_send_btn(s_ui_snap.deck[page][idx].id, "click");
    app_state_toggle_deck_btn(page, idx);
    led_flash_feedback(0, 229, 255, 160U);
}

static void home_qbtn_cb(lv_event_t *e)
{
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    trigger_deck_btn(0U, (uint8_t)idx);
}

static void deck_btn_cb(lv_event_t *e)
{
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    trigger_deck_btn(s_deck_page, (uint8_t)idx);
}

static void deck_page_cb(lv_event_t *e)
{
    (void)e;
    buzzer_play(BUZZ_TOUCH);
    s_deck_page = (s_deck_page == 0U) ? 1U : 0U;
    s_last_rev = 0U;
}

static uint8_t count_active_agents(const app_state_t *st, uint8_t *slot_map)
{
    uint8_t cnt = 0U;
    for (uint8_t i = 0; i < MAX_AGENTS; i++) {
        if (st->agents[i].used) {
            if (slot_map != NULL) { slot_map[cnt] = i; }
            cnt++;
        }
    }
    return cnt;
}

static void ag_prev_cb(lv_event_t *e)
{
    (void)e;
    buzzer_play(BUZZ_TOUCH);
    app_state_snapshot(&s_ui_snap);
    uint8_t cnt = count_active_agents(&s_ui_snap, NULL);
    if (cnt > 0U) {
        s_agent_page = (s_agent_page == 0U) ? (uint8_t)(cnt - 1U) : (uint8_t)(s_agent_page - 1U);
        s_last_rev = 0U;
    }
}

static void ag_next_cb(lv_event_t *e)
{
    (void)e;
    buzzer_play(BUZZ_TOUCH);
    app_state_snapshot(&s_ui_snap);
    uint8_t cnt = count_active_agents(&s_ui_snap, NULL);
    if (cnt > 0U) {
        s_agent_page = (uint8_t)((s_agent_page + 1U) % cnt);
        s_last_rev = 0U;
    }
}

static void resolve_agent_action(const char *id, bool confirm)
{
    uint32_t now = HAL_GetTick();
    app_state_resolve_agent(id, confirm, now);
    protocol_send_agent_resp(id, confirm);
    if (confirm) {
        buzzer_play(BUZZ_CONFIRM);
        led_flash_feedback(16, 185, 129, 400U);
    } else {
        buzzer_play(BUZZ_DENY);
        led_flash_feedback(244, 63, 94, 400U);
    }
    lv_obj_add_flag(s_ov_banner, LV_OBJ_FLAG_HIDDEN);
}

static void banner_ok_cb(lv_event_t *e)   { (void)e; resolve_agent_action(s_banner_agent_id, true); }
static void banner_no_cb(lv_event_t *e)   { (void)e; resolve_agent_action(s_banner_agent_id, false); }
static void banner_later_cb(lv_event_t *e)
{
    (void)e;
    buzzer_play(BUZZ_TOUCH);
    app_state_dismiss_agent_banner(s_banner_agent_id);
    lv_obj_add_flag(s_ov_banner, LV_OBJ_FLAG_HIDDEN);
}

static void ag_page_ok_cb(lv_event_t *e)
{
    (void)e;
    app_state_snapshot(&s_ui_snap);
    uint8_t map[MAX_AGENTS];
    uint8_t cnt = count_active_agents(&s_ui_snap, map);
    if (cnt > 0U && s_agent_page < cnt) {
        resolve_agent_action(s_ui_snap.agents[map[s_agent_page]].id, true);
    }
}

static void ag_page_no_cb(lv_event_t *e)
{
    (void)e;
    app_state_snapshot(&s_ui_snap);
    uint8_t map[MAX_AGENTS];
    uint8_t cnt = count_active_agents(&s_ui_snap, map);
    if (cnt > 0U && s_agent_page < cnt) {
        resolve_agent_action(s_ui_snap.agents[map[s_agent_page]].id, false);
    }
}

static void q_sub_cb(lv_event_t *e)
{
    uint32_t sub = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    buzzer_play(BUZZ_TOUCH);
    switch_quick_sub((uint8_t)sub);
}

static void q_vol_cb(lv_event_t *e)
{
    lv_obj_t *s = lv_event_get_target(e);
    int32_t v = lv_slider_get_value(s);
    app_state_snapshot(&s_ui_snap);
    app_state_set_vol((uint8_t)v, false, s_ui_snap.mic_muted, s_ui_snap.media_playing);
    protocol_send_vol((uint8_t)v, false, s_ui_snap.mic_muted);
}

static void q_bl_cb(lv_event_t *e)
{
    lv_obj_t *s = lv_event_get_target(e);
    uint8_t v = (uint8_t)lv_slider_get_value(s);
    app_state_set_brightness(v);
    lcd_set_backlight(v);
    if (s_cfg_save_cb != NULL) { s_cfg_save_cb(); }
}

static void q_mute_cb(lv_event_t *e)
{
    (void)e;
    buzzer_play(BUZZ_TOUCH);
    app_state_toggle_mute();
    app_state_snapshot(&s_ui_snap);
    protocol_send_vol(s_ui_snap.volume, s_ui_snap.muted, s_ui_snap.mic_muted);
}

static void q_mic_cb(lv_event_t *e)
{
    (void)e;
    buzzer_play(BUZZ_TOUCH);
    app_state_toggle_mic();
    app_state_snapshot(&s_ui_snap);
    protocol_send_vol(s_ui_snap.volume, s_ui_snap.muted, s_ui_snap.mic_muted);
}

static void q_media_cb(lv_event_t *e)
{
    const char *cmd = (const char *)lv_event_get_user_data(e);
    buzzer_play(BUZZ_TOUCH);
    if (strcmp(cmd, "play") == 0) { app_state_toggle_play(); }
    protocol_send_media(cmd);
}

static void q_knob_mode_cb(lv_event_t *e)
{
    (void)e;
    app_state_toggle_enc_mode();
    buzzer_play(BUZZ_TOUCH);
    if (s_cfg_save_cb != NULL) { s_cfg_save_cb(); }
}

static void apply_device_switches(void)
{
    bool bm = lv_obj_has_state(s_dev_sw_bmaster, LV_STATE_CHECKED);
    bool bt = lv_obj_has_state(s_dev_sw_btouch,  LV_STATE_CHECKED);
    bool be = lv_obj_has_state(s_dev_sw_benc,    LV_STATE_CHECKED);
    bool ba = lv_obj_has_state(s_dev_sw_balert,  LV_STATE_CHECKED);

    app_state_snapshot(&s_ui_snap);
    app_state_set_device_settings(s_ui_snap.led_enabled, s_ui_snap.led_test, bm, bt, be, ba);
    buzzer_set_config(bm, bt, be, ba);
    if (s_cfg_save_cb != NULL) { s_cfg_save_cb(); }
}

static void dev_sw_cb(lv_event_t *e)
{
    (void)e;
    apply_device_switches();
    buzzer_play(BUZZ_TOUCH);
}

static void dev_style_cb(lv_event_t *e)
{
    (void)e;
    buzzer_play(BUZZ_TOUCH);
    app_state_snapshot(&s_ui_snap);
    uint8_t next = (uint8_t)((s_ui_snap.ui_style + 1U) % 3U);
    app_state_set_appearance_and_power(next, s_ui_snap.dim_timeout_idx, s_ui_snap.baud_idx);
    apply_ui_style(next);
    if (s_cfg_save_cb != NULL) { s_cfg_save_cb(); }
}

static void dev_dim_cb(lv_event_t *e)
{
    (void)e;
    buzzer_play(BUZZ_TOUCH);
    app_state_snapshot(&s_ui_snap);
    uint8_t next = (uint8_t)((s_ui_snap.dim_timeout_idx + 1U) % 4U);
    app_state_set_appearance_and_power(s_ui_snap.ui_style, next, s_ui_snap.baud_idx);
    if (s_cfg_save_cb != NULL) { s_cfg_save_cb(); }
}

static void dev_baud_cb(lv_event_t *e)
{
    (void)e;
    buzzer_play(BUZZ_TOUCH);
    app_state_snapshot(&s_ui_snap);
    uint8_t next = (uint8_t)((s_ui_snap.baud_idx + 1U) % 2U);
    app_state_set_appearance_and_power(s_ui_snap.ui_style, s_ui_snap.dim_timeout_idx, next);
    serial_init(next == 1U ? 230400UL : 115200UL);
    if (s_cfg_save_cb != NULL) { s_cfg_save_cb(); }
}

static void q_cal_cb(lv_event_t *e)
{
    (void)e;
    buzzer_play(BUZZ_TOUCH);
    if (s_cal_cb != NULL) { s_cal_cb(); }
}

static void stor_drv_cb(lv_event_t *e)
{
    uint32_t d = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    buzzer_play(BUZZ_TOUCH);
    s_stor_drive = (d != 0U) ? 1U : 0U;
    s_last_rev = 0U;
}

static void stor_refresh_cb(lv_event_t *e)
{
    (void)e;
    buzzer_play(BUZZ_TOUCH);
    storage_mgr_request_refresh();
}

static void build_hud_and_dock(lv_obj_t *scr)
{
    lv_obj_t *hud = lv_obj_create(scr);
    lv_obj_set_pos(hud, 0, 0);
    lv_obj_set_size(hud, LCD_WIDTH, 34);
    lv_obj_set_style_bg_color(hud, C_CARD, 0);
    lv_obj_set_style_border_width(hud, 0, 0);
    lv_obj_set_style_radius(hud, 0, 0);
    lv_obj_set_style_pad_all(hud, 0, 0);
    lv_obj_clear_flag(hud, LV_OBJ_FLAG_SCROLLABLE);

    s_hud_mode = lv_label_create(hud);
    lv_obj_set_pos(s_hud_mode, 10, 9);
    lv_obj_set_style_text_font(s_hud_mode, &lv_font_montserrat_12, 0);

    s_hud_sys = lv_label_create(hud);
    lv_obj_set_pos(s_hud_sys, 56, 9);
    lv_obj_set_style_text_font(s_hud_sys, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(s_hud_sys, C_TEXT, 0);

    s_hud_sd = lv_label_create(hud);
    lv_obj_set_pos(s_hud_sd, 178, 9);
    lv_obj_set_style_text_font(s_hud_sd, &lv_font_montserrat_12, 0);
    lv_label_set_text(s_hud_sd, "SD");

    s_hud_usb = lv_label_create(hud);
    lv_obj_set_pos(s_hud_usb, 200, 9);
    lv_obj_set_style_text_font(s_hud_usb, &lv_font_montserrat_12, 0);
    lv_label_set_text(s_hud_usb, "USB");

    s_hud_agent_pill = lv_btn_create(hud);
    lv_obj_set_pos(s_hud_agent_pill, 236, 4);
    lv_obj_set_size(s_hud_agent_pill, 142, 26);
    lv_obj_set_style_radius(s_hud_agent_pill, 13, 0);
    lv_obj_set_style_shadow_width(s_hud_agent_pill, 0, 0);
    lv_obj_add_event_cb(s_hud_agent_pill, hud_agent_cb, LV_EVENT_CLICKED, NULL);
    s_hud_agent_lbl = lv_label_create(s_hud_agent_pill);
    lv_obj_set_style_text_font(s_hud_agent_lbl, &lv_font_montserrat_12, 0);
    lv_obj_center(s_hud_agent_lbl);

    lv_obj_t *vol_btn = lv_btn_create(hud);
    lv_obj_set_pos(vol_btn, 386, 4);
    lv_obj_set_size(vol_btn, 86, 26);
    lv_obj_set_style_bg_color(vol_btn, C_CARD2, 0);
    lv_obj_set_style_border_color(vol_btn, C_BORDER, 0);
    lv_obj_set_style_border_width(vol_btn, 1, 0);
    lv_obj_set_style_radius(vol_btn, 13, 0);
    lv_obj_set_style_shadow_width(vol_btn, 0, 0);
    lv_obj_add_event_cb(vol_btn, hud_vol_cb, LV_EVENT_CLICKED, NULL);
    s_hud_vol = lv_label_create(vol_btn);
    lv_obj_set_style_text_font(s_hud_vol, &lv_font_montserrat_12, 0);
    lv_obj_center(s_hud_vol);

    static const char *tab_names[TAB_COUNT] = { "Home", "Deck", "Agents", "Quick" };
    for (uint8_t i = 0; i < TAB_COUNT; i++) {
        s_dock_btns[i] = make_btn(scr, (int16_t)(8 + i * 117), 274, 112, 40,
                                  C_CARD, C_BORDER, tab_names[i],
                                  dock_cb, (void *)(uintptr_t)i);
        s_dock_bars[i] = lv_obj_create(s_dock_btns[i]);
        lv_obj_set_size(s_dock_bars[i], 56, 3);
        lv_obj_align(s_dock_bars[i], LV_ALIGN_TOP_MID, 0, -5);
        lv_obj_set_style_bg_color(s_dock_bars[i], C_CYAN, 0);
        lv_obj_set_style_border_width(s_dock_bars[i], 0, 0);
        lv_obj_set_style_radius(s_dock_bars[i], 2, 0);
    }
}

static void build_page_home(lv_obj_t *p)
{
    /* Left: 2x2 Grid of Hero Telemetry Cards (110x110 px each) */
    static const char *m_names[4] = { "CPU", "RAM", "GPU", "TEMP" };
    const lv_color_t m_cols[4] = { C_CYAN, C_VIOLET, C_EMERALD, C_AMBER };

    for (uint8_t i = 0; i < 4U; i++) {
        int16_t cx = (int16_t)(8 + (i % 2U) * 116);
        int16_t cy = (int16_t)(4 + (i / 2U) * 116);

        lv_obj_t *card = lv_obj_create(p);
        lv_obj_set_pos(card, cx, cy);
        lv_obj_set_size(card, 110, 110);
        style_card(card, 12);

        lv_obj_t *strip = lv_obj_create(card);
        lv_obj_set_pos(strip, 0, 12);
        lv_obj_set_size(strip, 4, 86);
        lv_obj_set_style_bg_color(strip, m_cols[i], 0);
        lv_obj_set_style_border_width(strip, 0, 0);
        lv_obj_set_style_radius(strip, 2, 0);

        lv_obj_t *nl = lv_label_create(card);
        lv_label_set_text(nl, m_names[i]);
        lv_obj_set_style_text_font(nl, &lv_font_montserrat_12, 0);
        lv_obj_set_style_text_color(nl, C_MUTED, 0);
        lv_obj_set_pos(nl, 14, 12);

        s_home_vals[i] = lv_label_create(card);
        lv_obj_set_style_text_font(s_home_vals[i], &lv_font_montserrat_22, 0);
        lv_obj_set_style_text_color(s_home_vals[i], C_TEXT, 0);
        lv_obj_set_pos(s_home_vals[i], 14, 34);

        s_home_bars[i] = lv_bar_create(card);
        lv_obj_set_pos(s_home_bars[i], 14, 82);
        lv_obj_set_size(s_home_bars[i], 84, 8);
        lv_bar_set_range(s_home_bars[i], 0, 100);
        lv_obj_set_style_bg_color(s_home_bars[i], C_BORDER, LV_PART_MAIN);
        lv_obj_set_style_bg_color(s_home_bars[i], m_cols[i], LV_PART_INDICATOR);
    }

    lv_obj_t *right = lv_obj_create(p);
    lv_obj_set_pos(right, 242, 4);
    lv_obj_set_size(right, 230, 152);
    style_card(right, 12);

    lv_obj_t *rhdr = lv_label_create(right);
    lv_label_set_text(rhdr, "RAPID ACTIONS");
    lv_obj_set_style_text_font(rhdr, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(rhdr, C_MUTED, 0);
    lv_obj_set_pos(rhdr, 12, 8);

    for (uint8_t i = 0; i < 4U; i++) {
        int16_t bx = (int16_t)(10 + (i % 2U) * 107);
        int16_t by = (int16_t)(28 + (i / 2U) * 58);
        s_home_qbtns[i] = make_btn(right, bx, by, 101, 50, C_CARD2, C_BORDER,
                                   NULL, home_qbtn_cb, (void *)(uintptr_t)i);
        s_home_qlbls[i] = lv_label_create(s_home_qbtns[i]);
        lv_obj_set_style_text_font(s_home_qlbls[i], &lv_font_montserrat_14, 0);
        lv_obj_center(s_home_qlbls[i]);
    }

    lv_obj_t *ag_card = lv_obj_create(p);
    lv_obj_set_pos(ag_card, 242, 164);
    lv_obj_set_size(ag_card, 230, 66);
    style_card(ag_card, 12);
    lv_obj_add_event_cb(ag_card, hud_agent_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *ahdr = lv_label_create(ag_card);
    lv_label_set_text(ahdr, "AGENTS LIVE  (TAP)");
    lv_obj_set_style_text_font(ahdr, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(ahdr, C_MUTED, 0);
    lv_obj_set_pos(ahdr, 12, 8);

    s_home_agent_lbl = lv_label_create(ag_card);
    lv_obj_set_pos(s_home_agent_lbl, 12, 30);
    lv_obj_set_style_text_font(s_home_agent_lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(s_home_agent_lbl, C_CYAN, 0);
}

static void build_page_deck(lv_obj_t *p)
{
    lv_obj_t *hdr = lv_label_create(p);
    lv_label_set_text(hdr, "STREAM DECK");
    lv_obj_set_style_text_font(hdr, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(hdr, C_MUTED, 0);
    lv_obj_set_pos(hdr, 12, 6);

    lv_obj_t *pg_btn = make_btn(p, 354, 0, 116, 26, C_CARD2, C_CYAN, NULL, deck_page_cb, NULL);
    s_deck_page_lbl = lv_label_create(pg_btn);
    lv_obj_set_style_text_font(s_deck_page_lbl, &lv_font_montserrat_12, 0);
    lv_obj_center(s_deck_page_lbl);

    for (uint8_t i = 0; i < DECK_BTNS_PAGE; i++) {
        int16_t bx = (int16_t)(10 + (i % 4U) * 116);
        int16_t by = (int16_t)(34 + (i / 4U) * 98);
        s_deck_btns[i] = make_btn(p, bx, by, 108, 88, C_CARD, C_BORDER,
                                  NULL, deck_btn_cb, (void *)(uintptr_t)i);

        s_deck_bars[i] = lv_obj_create(s_deck_btns[i]);
        lv_obj_set_size(s_deck_bars[i], 76, 4);
        lv_obj_align(s_deck_bars[i], LV_ALIGN_TOP_MID, 0, -4);
        lv_obj_set_style_border_width(s_deck_bars[i], 0, 0);
        lv_obj_set_style_radius(s_deck_bars[i], 2, 0);

        s_deck_lbls[i] = lv_label_create(s_deck_btns[i]);
        lv_obj_set_style_text_font(s_deck_lbls[i], &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(s_deck_lbls[i], C_TEXT, 0);
        lv_obj_center(s_deck_lbls[i]);
    }
}

static void build_page_agents(lv_obj_t *p)
{
    /* Top Pager Bar */
    (void)make_btn(p, 8, 2, 74, 30, C_CARD2, C_BORDER, "< Prev", ag_prev_cb, NULL);
    s_ag_pager_lbl = lv_label_create(p);
    lv_obj_set_pos(s_ag_pager_lbl, 94, 9);
    lv_obj_set_width(s_ag_pager_lbl, 292);
    lv_obj_set_style_text_align(s_ag_pager_lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(s_ag_pager_lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(s_ag_pager_lbl, C_TEXT, 0);
    (void)make_btn(p, 398, 2, 74, 30, C_CARD2, C_BORDER, "Next >", ag_next_cb, NULL);

    /* Left Terminal Card: Neofetch ASCII Logo */
    s_ag_term_card = lv_obj_create(p);
    lv_obj_set_pos(s_ag_term_card, 8, 38);
    lv_obj_set_size(s_ag_term_card, 176, 192);
    style_card(s_ag_term_card, 12);
    lv_obj_set_style_bg_color(s_ag_term_card, C_TERM, 0);

    s_ag_ascii = lv_label_create(s_ag_term_card);
    lv_label_set_recolor(s_ag_ascii, true);
    lv_obj_set_style_text_font(s_ag_ascii, &font_neofetch_8, 0);
    lv_obj_set_style_text_line_space(s_ag_ascii, 2, 0);
    lv_obj_align(s_ag_ascii, LV_ALIGN_CENTER, 0, -10);

    s_ag_brand = lv_label_create(s_ag_term_card);
    lv_obj_set_style_text_font(s_ag_brand, &lv_font_montserrat_14, 0);
    lv_obj_align(s_ag_brand, LV_ALIGN_BOTTOM_MID, 0, -10);

    /* Right Info Card: Full Agent Details + Confirm/Deny */
    s_ag_info_card = lv_obj_create(p);
    lv_obj_set_pos(s_ag_info_card, 192, 38);
    lv_obj_set_size(s_ag_info_card, 280, 192);
    style_card(s_ag_info_card, 12);

    s_ag_title = lv_label_create(s_ag_info_card);
    lv_obj_set_pos(s_ag_title, 12, 10);
    lv_obj_set_style_text_font(s_ag_title, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(s_ag_title, C_TEXT, 0);

    s_ag_badge = lv_obj_create(s_ag_info_card);
    lv_obj_set_pos(s_ag_badge, 180, 8);
    lv_obj_set_size(s_ag_badge, 88, 22);
    lv_obj_set_style_border_width(s_ag_badge, 0, 0);
    lv_obj_set_style_radius(s_ag_badge, 11, 0);
    lv_obj_clear_flag(s_ag_badge, LV_OBJ_FLAG_SCROLLABLE);
    s_ag_badge_lbl = lv_label_create(s_ag_badge);
    lv_obj_set_style_text_font(s_ag_badge_lbl, &lv_font_montserrat_12, 0);
    lv_obj_center(s_ag_badge_lbl);

    s_ag_meta = lv_label_create(s_ag_info_card);
    lv_obj_set_pos(s_ag_meta, 12, 36);
    lv_obj_set_style_text_font(s_ag_meta, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(s_ag_meta, C_MUTED, 0);

    s_ag_msg = lv_label_create(s_ag_info_card);
    lv_obj_set_pos(s_ag_msg, 12, 74);
    lv_obj_set_width(s_ag_msg, 256);
    lv_label_set_long_mode(s_ag_msg, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(s_ag_msg, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(s_ag_msg, C_TEXT, 0);

    s_ag_btn_ok = make_btn(s_ag_info_card, 12, 138, 124, 42, C_EMERALD, C_EMERALD,
                           "CONFIRM", ag_page_ok_cb, NULL);
    s_ag_btn_no = make_btn(s_ag_info_card, 144, 138, 124, 42, C_ROSE, C_ROSE,
                           "DENY", ag_page_no_cb, NULL);
}

static lv_obj_t *make_setting_row(lv_obj_t *parent, int16_t x, int16_t y, const char *lbl_txt)
{
    lv_obj_t *lbl = lv_label_create(parent);
    lv_label_set_text(lbl, lbl_txt);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(lbl, C_TEXT, 0);
    lv_obj_set_pos(lbl, x, (int16_t)(y + 6));

    lv_obj_t *sw = lv_switch_create(parent);
    lv_obj_set_pos(sw, (int16_t)(x + 150), y);
    lv_obj_add_event_cb(sw, dev_sw_cb, LV_EVENT_VALUE_CHANGED, NULL);
    return sw;
}

static void build_page_quick(lv_obj_t *p)
{
    /* Sub-tab Toggle Bar (3 sub-tabs: Controls | Device | Storage) */
    s_q_sub_btns[0] = make_btn(p, 8,   2, 148, 28, C_CARD2, C_CYAN,   "Controls", q_sub_cb, (void *)0);
    s_q_sub_btns[1] = make_btn(p, 166, 2, 148, 28, C_CARD,  C_BORDER, "Device",   q_sub_cb, (void *)1);
    s_q_sub_btns[2] = make_btn(p, 324, 2, 148, 28, C_CARD,  C_BORDER, "Storage",  q_sub_cb, (void *)2);

    for (uint8_t i = 0; i < 3U; i++) {
        s_q_sub_views[i] = lv_obj_create(p);
        lv_obj_set_pos(s_q_sub_views[i], 0, 34);
        lv_obj_set_size(s_q_sub_views[i], LCD_WIDTH, 200);
        lv_obj_set_style_bg_opa(s_q_sub_views[i], LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(s_q_sub_views[i], 0, 0);
        lv_obj_set_style_pad_all(s_q_sub_views[i], 0, 0);
        lv_obj_clear_flag(s_q_sub_views[i], LV_OBJ_FLAG_SCROLLABLE);
    }

    /* Sub-view 0: PC Controls */
    lv_obj_t *c1 = lv_obj_create(s_q_sub_views[0]);
    lv_obj_set_pos(c1, 8, 2);
    lv_obj_set_size(c1, 228, 194);
    style_card(c1, 12);

    s_q_vol_lbl = lv_label_create(c1);
    lv_obj_set_pos(s_q_vol_lbl, 12, 8);
    lv_obj_set_style_text_font(s_q_vol_lbl, &lv_font_montserrat_14, 0);

    s_q_vol_sld = lv_slider_create(c1);
    lv_obj_set_pos(s_q_vol_sld, 14, 34);
    lv_obj_set_size(s_q_vol_sld, 198, 14);
    lv_slider_set_range(s_q_vol_sld, 0, 100);
    lv_obj_set_style_bg_color(s_q_vol_sld, C_BORDER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_q_vol_sld, C_CYAN, LV_PART_INDICATOR);
    lv_obj_add_event_cb(s_q_vol_sld, q_vol_cb, LV_EVENT_VALUE_CHANGED, NULL);

    s_q_mute_btn = make_btn(c1, 12, 62, 98, 36, C_CARD2, C_BORDER, "Mute", q_mute_cb, NULL);
    s_q_mic_btn  = make_btn(c1, 118, 62, 98, 36, C_CARD2, C_BORDER, "Mic", q_mic_cb, NULL);

    (void)make_btn(c1, 12, 108, 62, 40, C_CARD2, C_BORDER, "<<", q_media_cb, (void *)"prev");
    lv_obj_t *pb = make_btn(c1, 82, 108, 64, 40, C_VIOLET, C_VIOLET, NULL, q_media_cb, (void *)"play");
    s_q_play_lbl = lv_label_create(pb);
    lv_obj_set_style_text_font(s_q_play_lbl, &lv_font_montserrat_14, 0);
    lv_obj_center(s_q_play_lbl);
    (void)make_btn(c1, 154, 108, 62, 40, C_CARD2, C_BORDER, ">>", q_media_cb, (void *)"next");

    s_q_notif_lbl = lv_label_create(c1);
    lv_obj_set_pos(s_q_notif_lbl, 12, 160);
    lv_obj_set_width(s_q_notif_lbl, 204);
    lv_label_set_long_mode(s_q_notif_lbl, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(s_q_notif_lbl, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(s_q_notif_lbl, C_MUTED, 0);

    lv_obj_t *c2 = lv_obj_create(s_q_sub_views[0]);
    lv_obj_set_pos(c2, 244, 2);
    lv_obj_set_size(c2, 228, 194);
    style_card(c2, 12);

    s_q_bl_lbl = lv_label_create(c2);
    lv_obj_set_pos(s_q_bl_lbl, 12, 8);
    lv_obj_set_style_text_font(s_q_bl_lbl, &lv_font_montserrat_14, 0);

    s_q_bl_sld = lv_slider_create(c2);
    lv_obj_set_pos(s_q_bl_sld, 14, 34);
    lv_obj_set_size(s_q_bl_sld, 198, 14);
    lv_slider_set_range(s_q_bl_sld, 10, 100);
    lv_obj_set_style_bg_color(s_q_bl_sld, C_BORDER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_q_bl_sld, C_AMBER, LV_PART_INDICATOR);
    lv_obj_add_event_cb(s_q_bl_sld, q_bl_cb, LV_EVENT_VALUE_CHANGED, NULL);

    lv_obj_t *kb = make_btn(c2, 12, 70, 204, 38, C_CARD2, C_CYAN, NULL, q_knob_mode_cb, NULL);
    s_q_knob_lbl = lv_label_create(kb);
    lv_obj_set_style_text_font(s_q_knob_lbl, &lv_font_montserrat_14, 0);
    lv_obj_center(s_q_knob_lbl);

    lv_obj_t *hint = lv_label_create(c2);
    lv_label_set_text(hint, "Hold knob: Vol <-> Bright\nPress knob: Mute");
    lv_obj_set_style_text_font(hint, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(hint, C_MUTED, 0);
    lv_obj_set_pos(hint, 12, 128);

    /* Sub-view 1: Device Settings (Buzzer, UI Style, Auto-Dim, Baud, Calibrate) */
    lv_obj_t *d1 = lv_obj_create(s_q_sub_views[1]);
    lv_obj_set_pos(d1, 8, 2);
    lv_obj_set_size(d1, 228, 194);
    style_card(d1, 12);

    lv_obj_t *bhdr = lv_label_create(d1);
    lv_label_set_text(bhdr, "BUZZER SETTINGS");
    lv_obj_set_style_text_font(bhdr, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(bhdr, C_MUTED, 0);
    lv_obj_set_pos(bhdr, 12, 8);

    s_dev_sw_bmaster = make_setting_row(d1, 12, 32,  "Buzzer Master");
    s_dev_sw_btouch  = make_setting_row(d1, 12, 70,  "Touch Click");
    s_dev_sw_benc    = make_setting_row(d1, 12, 108, "Encoder Beep");
    s_dev_sw_balert  = make_setting_row(d1, 12, 146, "Agent Alert");

    lv_obj_t *d2 = lv_obj_create(s_q_sub_views[1]);
    lv_obj_set_pos(d2, 244, 2);
    lv_obj_set_size(d2, 228, 194);
    style_card(d2, 12);

    lv_obj_t *lhdr = lv_label_create(d2);
    lv_label_set_text(lhdr, "SYSTEM & APPEARANCE");
    lv_obj_set_style_text_font(lhdr, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(lhdr, C_MUTED, 0);
    lv_obj_set_pos(lhdr, 12, 8);

    lv_obj_t *st_btn = make_btn(d2, 12, 30, 204, 34, C_CARD2, C_VIOLET, NULL, dev_style_cb, NULL);
    s_dev_style_lbl = lv_label_create(st_btn);
    lv_obj_set_style_text_font(s_dev_style_lbl, &lv_font_montserrat_14, 0);
    lv_obj_center(s_dev_style_lbl);

    lv_obj_t *dm_btn = make_btn(d2, 12, 70, 204, 34, C_CARD2, C_AMBER, NULL, dev_dim_cb, NULL);
    s_dev_dim_lbl = lv_label_create(dm_btn);
    lv_obj_set_style_text_font(s_dev_dim_lbl, &lv_font_montserrat_14, 0);
    lv_obj_center(s_dev_dim_lbl);

    lv_obj_t *bd_btn = make_btn(d2, 12, 110, 204, 34, C_CARD2, C_BORDER, NULL, dev_baud_cb, NULL);
    s_dev_baud_lbl = lv_label_create(bd_btn);
    lv_obj_set_style_text_font(s_dev_baud_lbl, &lv_font_montserrat_14, 0);
    lv_obj_center(s_dev_baud_lbl);

    (void)make_btn(d2, 12, 150, 204, 36, C_CARD2, C_CYAN, "5-Pt Touch Calibrate", q_cal_cb, NULL);

    /* Sub-view 2: Read-Only SD (0:) & USB (1:) File Browser */
    s_stor_drv_btns[0] = make_btn(s_q_sub_views[2], 8,   2, 148, 32, C_CARD2, C_CYAN,   "SD Card (0:)", stor_drv_cb, (void *)0);
    s_stor_drv_btns[1] = make_btn(s_q_sub_views[2], 166, 2, 148, 32, C_CARD,  C_BORDER, "USB Stick (1:)", stor_drv_cb, (void *)1);
    (void)make_btn(s_q_sub_views[2], 324, 2, 148, 32, C_CARD2, C_VIOLET, "Refresh", stor_refresh_cb, NULL);

    lv_obj_t *sc = lv_obj_create(s_q_sub_views[2]);
    lv_obj_set_pos(sc, 8, 40);
    lv_obj_set_size(sc, 464, 156);
    style_card(sc, 12);
    lv_obj_set_style_bg_color(sc, C_TERM, 0);

    s_stor_status_lbl = lv_label_create(sc);
    lv_obj_set_pos(s_stor_status_lbl, 12, 8);
    lv_obj_set_style_text_font(s_stor_status_lbl, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(s_stor_status_lbl, C_CYAN, 0);

    s_stor_list_lbl = lv_label_create(sc);
    lv_obj_set_pos(s_stor_list_lbl, 12, 30);
    lv_obj_set_width(s_stor_list_lbl, 440);
    lv_obj_set_style_text_font(s_stor_list_lbl, &lv_font_unscii_8, 0);
    lv_obj_set_style_text_line_space(s_stor_list_lbl, 5, 0);
    lv_obj_set_style_text_color(s_stor_list_lbl, C_TEXT, 0);

    switch_quick_sub(0U);
}

static void build_overlays(lv_obj_t *scr)
{
    s_ov_banner = lv_obj_create(scr);
    lv_obj_set_pos(s_ov_banner, 20, 56);
    lv_obj_set_size(s_ov_banner, 440, 154);
    lv_obj_set_style_bg_color(s_ov_banner, lv_color_hex(0x131926), 0);
    lv_obj_set_style_bg_opa(s_ov_banner, LV_OPA_90, 0);
    lv_obj_set_style_border_color(s_ov_banner, C_AMBER, 0);
    lv_obj_set_style_border_width(s_ov_banner, 2, 0);
    lv_obj_set_style_radius(s_ov_banner, 14, 0);
    lv_obj_clear_flag(s_ov_banner, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_ov_banner, LV_OBJ_FLAG_HIDDEN);

    s_ov_banner_title = lv_label_create(s_ov_banner);
    lv_obj_set_pos(s_ov_banner_title, 12, 6);
    lv_obj_set_style_text_font(s_ov_banner_title, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(s_ov_banner_title, C_AMBER, 0);

    s_ov_banner_msg = lv_label_create(s_ov_banner);
    lv_obj_set_pos(s_ov_banner_msg, 12, 34);
    lv_obj_set_width(s_ov_banner_msg, 408);
    lv_label_set_long_mode(s_ov_banner_msg, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(s_ov_banner_msg, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(s_ov_banner_msg, C_TEXT, 0);

    (void)make_btn(s_ov_banner, 12, 86, 146, 44, C_EMERALD, C_EMERALD, "CONFIRM", banner_ok_cb, NULL);
    (void)make_btn(s_ov_banner, 168, 86, 134, 44, C_ROSE, C_ROSE, "DENY", banner_no_cb, NULL);
    (void)make_btn(s_ov_banner, 312, 86, 100, 44, C_CARD2, C_BORDER, "Later", banner_later_cb, NULL);

    s_ov_osd = lv_obj_create(scr);
    lv_obj_set_size(s_ov_osd, 236, 56);
    lv_obj_align(s_ov_osd, LV_ALIGN_TOP_MID, 0, 42);
    lv_obj_set_style_bg_color(s_ov_osd, lv_color_hex(0x111622), 0);
    lv_obj_set_style_bg_opa(s_ov_osd, LV_OPA_90, 0);
    lv_obj_set_style_border_color(s_ov_osd, C_CYAN, 0);
    lv_obj_set_style_border_width(s_ov_osd, 2, 0);
    lv_obj_set_style_radius(s_ov_osd, 14, 0);
    lv_obj_clear_flag(s_ov_osd, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_ov_osd, LV_OBJ_FLAG_HIDDEN);

    s_ov_osd_lbl = lv_label_create(s_ov_osd);
    lv_obj_set_style_text_font(s_ov_osd_lbl, &lv_font_montserrat_14, 0);
    lv_obj_align(s_ov_osd_lbl, LV_ALIGN_TOP_MID, 0, -4);

    s_ov_osd_bar = lv_bar_create(s_ov_osd);
    lv_obj_set_size(s_ov_osd_bar, 196, 10);
    lv_obj_align(s_ov_osd_bar, LV_ALIGN_BOTTOM_MID, 0, 2);
    lv_bar_set_range(s_ov_osd_bar, 0, 100);
    lv_obj_set_style_bg_color(s_ov_osd_bar, C_BORDER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_ov_osd_bar, C_CYAN, LV_PART_INDICATOR);

    s_ov_toast = lv_obj_create(scr);
    lv_obj_set_pos(s_ov_toast, 30, 38);
    lv_obj_set_size(s_ov_toast, 420, 36);
    lv_obj_set_style_bg_color(s_ov_toast, C_CARD2, 0);
    lv_obj_set_style_bg_opa(s_ov_toast, LV_OPA_90, 0);
    lv_obj_set_style_border_color(s_ov_toast, C_VIOLET, 0);
    lv_obj_set_style_border_width(s_ov_toast, 1, 0);
    lv_obj_set_style_radius(s_ov_toast, 10, 0);
    lv_obj_clear_flag(s_ov_toast, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_ov_toast, LV_OBJ_FLAG_HIDDEN);

    s_ov_toast_lbl = lv_label_create(s_ov_toast);
    lv_obj_set_width(s_ov_toast_lbl, 396);
    lv_label_set_long_mode(s_ov_toast_lbl, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(s_ov_toast_lbl, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(s_ov_toast_lbl, C_TEXT, 0);
    lv_obj_center(s_ov_toast_lbl);
}

void ui_app_init(ui_cal_cb_t on_calibrate, ui_cfg_save_cb_t on_cfg_save)
{
    s_cal_cb      = on_calibrate;
    s_cfg_save_cb = on_cfg_save;

    init_shared_styles();
    app_state_snapshot(&s_ui_snap);
    apply_ui_style(s_ui_snap.ui_style);

    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, C_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    build_hud_and_dock(scr);

    for (uint8_t i = 0; i < TAB_COUNT; i++) {
        s_pages[i] = lv_obj_create(scr);
        lv_obj_set_pos(s_pages[i], 0, 36);
        lv_obj_set_size(s_pages[i], LCD_WIDTH, 234);
        lv_obj_set_style_bg_opa(s_pages[i], LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(s_pages[i], 0, 0);
        lv_obj_set_style_pad_all(s_pages[i], 0, 0);
        lv_obj_clear_flag(s_pages[i], LV_OBJ_FLAG_SCROLLABLE);
    }

    build_page_home(s_pages[TAB_HOME]);
    build_page_deck(s_pages[TAB_DECK]);
    build_page_agents(s_pages[TAB_AGENTS]);
    build_page_quick(s_pages[TAB_QUICK]);
    build_overlays(scr);

    switch_tab(TAB_HOME);
    s_last_rev = 0U;
    ui_app_tick(HAL_GetTick());
}

void ui_app_show_osd(const char *title, uint8_t value, bool muted)
{
    if (s_ov_osd == NULL) { return; }
    if (muted) {
        lv_label_set_text_fmt(s_ov_osd_lbl, "%s: MUTED", title);
        lv_obj_set_style_border_color(s_ov_osd, C_ROSE, 0);
    } else {
        lv_label_set_text_fmt(s_ov_osd_lbl, "%s: %u%%", title, (unsigned)value);
        lv_obj_set_style_border_color(s_ov_osd, C_CYAN, 0);
    }
    lv_bar_set_value(s_ov_osd_bar, muted ? 0 : value, LV_ANIM_OFF);
    lv_obj_clear_flag(s_ov_osd, LV_OBJ_FLAG_HIDDEN);
    s_osd_hide_ms = HAL_GetTick() + 1500U;
}

static void sync_agent_page(const app_state_t *st, uint32_t now_ms)
{
    uint8_t map[MAX_AGENTS];
    uint8_t cnt = count_active_agents(st, map);
    if (cnt == 0U) {
        lv_label_set_text(s_ag_pager_lbl, "0 / 0  NO AGENTS");
        lv_label_set_text(s_ag_ascii, s_ascii_generic);
        lv_label_set_text(s_ag_brand, "IDLE");
        lv_label_set_text(s_ag_title, "No Active Agents");
        lv_label_set_text(s_ag_meta, "Waiting for companion app...");
        lv_label_set_text(s_ag_msg, "");
        lv_obj_add_flag(s_ag_btn_ok, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_ag_btn_no, LV_OBJ_FLAG_HIDDEN);
        return;
    }

    if (s_agent_page >= cnt) { s_agent_page = 0U; }
    const agent_info_t *a = &st->agents[map[s_agent_page]];

    const char *ascii = s_ascii_generic;
    const char *brand = "AGENT";
    lv_color_t  bcol  = C_MUTED;
    int16_t     lspace = 2;
    if (a->kind == AGENT_KIND_ANTIGRAVITY) {
        ascii = s_ascii_antigravity; brand = "ANTIGRAVITY"; bcol = lv_color_hex(0x4285F4); lspace = 2;
    } else if (a->kind == AGENT_KIND_CLAUDE) {
        ascii = s_ascii_claude; brand = "CLAUDE CODE"; bcol = lv_color_hex(0xD97757); lspace = 0;
    } else if (a->kind == AGENT_KIND_CODEX) {
        ascii = s_ascii_codex; brand = "CODEX"; bcol = C_EMERALD; lspace = 1;
    } else if (a->kind == AGENT_KIND_COPILOT) {
        ascii = s_ascii_copilot; brand = "COPILOT"; bcol = lv_color_hex(0x58A6FF); lspace = 1;
    }

    lv_label_set_text_fmt(s_ag_pager_lbl, "%u / %u   %s",
                          (unsigned)(s_agent_page + 1U), (unsigned)cnt, brand);
    lv_obj_set_style_text_line_space(s_ag_ascii, lspace, 0);
    lv_label_set_text(s_ag_ascii, ascii);
    lv_obj_align(s_ag_ascii, LV_ALIGN_CENTER, 0, -10);
    lv_label_set_text(s_ag_brand, brand);
    lv_obj_set_style_text_color(s_ag_brand, bcol, 0);
    lv_obj_set_style_border_color(s_ag_term_card, bcol, 0);

    lv_label_set_text(s_ag_title, a->name);

    const char *st_txt = "IDLE";
    lv_color_t  st_col = C_MUTED;
    if (a->state == AGENT_RUNNING)            { st_txt = "RUNNING"; st_col = C_CYAN; }
    else if (a->state == AGENT_WAIT_APPROVAL) { st_txt = "WAITING"; st_col = C_AMBER; }
    else if (a->state == AGENT_DONE)          { st_txt = "DONE";    st_col = C_EMERALD; }
    else if (a->state == AGENT_ERROR)         { st_txt = "ERROR";   st_col = C_ROSE; }

    lv_obj_set_style_bg_color(s_ag_badge, st_col, 0);
    lv_label_set_text(s_ag_badge_lbl, st_txt);
    lv_obj_set_style_text_color(s_ag_badge_lbl, C_BG, 0);

    uint32_t up_s = (now_ms >= a->since_ms) ? ((now_ms - a->since_ms) / 1000U) : 0U;
    lv_label_set_text_fmt(s_ag_meta, "Model : %s\nUptime: %lus   ID: %s",
                          (a->model[0] != '\0') ? a->model : "default",
                          (unsigned long)up_s, a->id);
    lv_label_set_text(s_ag_msg, a->msg);

    if (a->state == AGENT_WAIT_APPROVAL) {
        lv_obj_clear_flag(s_ag_btn_ok, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(s_ag_btn_no, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_border_color(s_ag_info_card, C_AMBER, 0);
    } else {
        lv_obj_add_flag(s_ag_btn_ok, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_ag_btn_no, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_border_color(s_ag_info_card, C_BORDER, 0);
    }
}

static void sync_sw(lv_obj_t *sw, bool on)
{
    if (on) { lv_obj_add_state(sw, LV_STATE_CHECKED); }
    else    { lv_obj_clear_state(sw, LV_STATE_CHECKED); }
}

static void sync_ui_from_state(const app_state_t *st, uint32_t now_ms)
{
    uint8_t run_cnt = 0U, wait_cnt = 0U;
    const agent_info_t *banner_ag = NULL;

    for (uint8_t i = 0; i < MAX_AGENTS; i++) {
        if (!st->agents[i].used) { continue; }
        if (st->agents[i].state == AGENT_RUNNING) { run_cnt++; }
        if (st->agents[i].state == AGENT_WAIT_APPROVAL) {
            wait_cnt++;
            if (banner_ag == NULL && !st->agents[i].banner_dismissed) {
                banner_ag = &st->agents[i];
            }
        }
    }

    if (wait_cnt > 0U) {
        led_set_mode(LED_MODE_AMBER_ALERT);
    } else if (run_cnt > 0U) {
        led_set_mode(LED_MODE_AGENT_CHASE);
    } else {
        led_set_mode(LED_MODE_CYAN_BREATH);
    }

    /* HUD */
    if (st->pc_connected) {
        lv_label_set_text(s_hud_mode, "LIVE");
        lv_obj_set_style_text_color(s_hud_mode, C_EMERALD, 0);
    } else {
        lv_label_set_text(s_hud_mode, "OFFL");
        lv_obj_set_style_text_color(s_hud_mode, C_ROSE, 0);
    }

    lv_label_set_text_fmt(s_hud_sys, "CPU %u%% RAM %u%%",
                          (unsigned)st->sys.cpu, (unsigned)st->sys.ram);
    lv_obj_set_style_text_color(s_hud_sd,  st->sd_mounted  ? C_EMERALD : C_MUTED, 0);
    lv_obj_set_style_text_color(s_hud_usb, st->usb_mounted ? C_EMERALD : C_MUTED, 0);

    if (wait_cnt > 0U) {
        lv_obj_set_style_bg_color(s_hud_agent_pill, C_AMBER, 0);
        lv_obj_set_style_text_color(s_hud_agent_lbl, C_BG, 0);
        lv_label_set_text_fmt(s_hud_agent_lbl, "%u RUN | %u WAIT!", (unsigned)run_cnt, (unsigned)wait_cnt);
    } else {
        lv_obj_set_style_bg_color(s_hud_agent_pill, C_CARD2, 0);
        lv_obj_set_style_text_color(s_hud_agent_lbl, C_CYAN, 0);
        lv_label_set_text_fmt(s_hud_agent_lbl, "%u RUN | 0 WAIT", (unsigned)run_cnt);
    }

    if (st->muted) {
        lv_label_set_text(s_hud_vol, "MUTED");
        lv_obj_set_style_text_color(s_hud_vol, C_ROSE, 0);
    } else {
        lv_label_set_text_fmt(s_hud_vol, "VOL %u%%", (unsigned)st->volume);
        lv_obj_set_style_text_color(s_hud_vol, C_TEXT, 0);
    }

    /* Home Split */
    const uint8_t vals[4] = { st->sys.cpu, st->sys.ram, st->sys.gpu, st->sys.temp_c };
    for (uint8_t i = 0; i < 4U; i++) {
        lv_bar_set_value(s_home_bars[i], st->pc_connected ? ((vals[i] > 100U) ? 100 : vals[i]) : 0, LV_ANIM_OFF);
        if (!st->pc_connected) { lv_label_set_text(s_home_vals[i], "--"); }
        else if (i == 3U)      { lv_label_set_text_fmt(s_home_vals[i], "%uC", (unsigned)vals[i]); }
        else                   { lv_label_set_text_fmt(s_home_vals[i], "%u%%", (unsigned)vals[i]); }
        lv_label_set_text(s_home_qlbls[i], st->deck[0][i].label);
        lv_obj_set_style_border_color(s_home_qbtns[i], lv_color_hex(st->deck[0][i].color), 0);
    }
    lv_label_set_text_fmt(s_home_agent_lbl, "%u running  |  %u waiting",
                          (unsigned)run_cnt, (unsigned)wait_cnt);

    /* Deck */
    lv_label_set_text_fmt(s_deck_page_lbl, "Page %u / %u", (unsigned)(s_deck_page + 1U), (unsigned)DECK_PAGES);
    for (uint8_t i = 0; i < DECK_BTNS_PAGE; i++) {
        const deck_btn_t *b = &st->deck[s_deck_page][i];
        lv_label_set_text(s_deck_lbls[i], b->label);
        lv_obj_set_style_bg_color(s_deck_bars[i], lv_color_hex(b->color), 0);
        lv_obj_set_style_border_color(s_deck_btns[i],
                                      b->active_toggle ? lv_color_hex(b->color) : C_BORDER, 0);
        lv_obj_set_style_border_width(s_deck_btns[i], b->active_toggle ? 2 : 1, 0);
    }

    /* Neofetch Agent Page */
    sync_agent_page(st, now_ms);

    /* Quick Controls + Device Settings */
    lv_slider_set_value(s_q_vol_sld, st->volume, LV_ANIM_OFF);
    lv_label_set_text_fmt(s_q_vol_lbl, st->muted ? "Master Vol: MUTED" : "Master Vol: %u%%",
                          (unsigned)st->volume);
    lv_obj_set_style_border_color(s_q_mute_btn, st->muted ? C_ROSE : C_BORDER, 0);
    lv_obj_set_style_border_color(s_q_mic_btn, st->mic_muted ? C_ROSE : C_BORDER, 0);
    lv_label_set_text(s_q_play_lbl, st->media_playing ? "||" : ">");
    lv_slider_set_value(s_q_bl_sld, st->brightness, LV_ANIM_OFF);
    lv_label_set_text_fmt(s_q_bl_lbl, "Backlight: %u%%", (unsigned)st->brightness);
    lv_label_set_text(s_q_knob_lbl, (st->enc_mode == 0U) ? "Knob: Volume" : "Knob: Backlight");
    lv_label_set_text_fmt(s_q_notif_lbl, "[%s] %s",
                          st->latest_notify.app, st->latest_notify.title);

    sync_sw(s_dev_sw_bmaster, st->beep_master);
    sync_sw(s_dev_sw_btouch,  st->beep_touch);
    sync_sw(s_dev_sw_benc,    st->beep_encoder);
    sync_sw(s_dev_sw_balert,  st->beep_alert);

    static const char *style_names[3] = { "Style: Rounded", "Style: Flat", "Style: Minimal" };
    static const char *dim_names[4]   = { "Auto-Dim: Off", "Auto-Dim: 60s", "Auto-Dim: 180s", "Auto-Dim: 300s" };
    lv_label_set_text(s_dev_style_lbl, style_names[st->ui_style % 3U]);
    lv_label_set_text(s_dev_dim_lbl,   dim_names[st->dim_timeout_idx % 4U]);
    lv_label_set_text(s_dev_baud_lbl,  (st->baud_idx == 1U) ? "Serial: 230400" : "Serial: 115200");

    /* Storage Browser (Read-Only) */
    lv_obj_set_style_border_color(s_stor_drv_btns[0], (s_stor_drive == 0U) ? C_CYAN : C_BORDER, 0);
    lv_obj_set_style_border_color(s_stor_drv_btns[1], (s_stor_drive == 1U) ? C_CYAN : C_BORDER, 0);
    bool mounted = (s_stor_drive == 0U) ? st->sd_mounted : st->usb_mounted;
    uint8_t fcnt = (s_stor_drive == 0U) ? st->sd_count   : st->usb_count;
    const storage_entry_t *files = (s_stor_drive == 0U) ? st->sd_files : st->usb_files;

    if (!mounted) {
        lv_label_set_text_fmt(s_stor_status_lbl, "%s: Not Inserted / Unmounted (Read-Only)",
                              (s_stor_drive == 0U) ? "SD (0:)" : "USB (1:)");
        lv_label_set_text(s_stor_list_lbl, "Insert FAT32 media to browse files\nor load DECK.TXT offline profile.");
    } else {
        lv_label_set_text_fmt(s_stor_status_lbl, "%s: Mounted (Read-Only) - %u items shown",
                              (s_stor_drive == 0U) ? "SD (0:)" : "USB (1:)", (unsigned)fcnt);
        static char list_buf[360];
        list_buf[0] = '\0';
        size_t pos = 0U;
        for (uint8_t i = 0; i < fcnt && i < MAX_STOR_FILES; i++) {
            int n;
            if (files[i].is_dir) {
                n = snprintf(&list_buf[pos], sizeof(list_buf) - pos, "[DIR]  %-14s\n", files[i].name);
            } else {
                n = snprintf(&list_buf[pos], sizeof(list_buf) - pos, "[FILE] %-14s %4lu KB\n",
                             files[i].name, (unsigned long)files[i].size_kb);
            }
            if (n > 0 && (pos + (size_t)n) < sizeof(list_buf)) {
                pos += (size_t)n;
            }
        }
        if (fcnt == 0U) {
            snprintf(list_buf, sizeof(list_buf), "(Empty root directory)");
        }
        lv_label_set_text(s_stor_list_lbl, list_buf);
    }

    /* Floating Approval Banner */
    if (banner_ag != NULL) {
        bool was_hidden = lv_obj_has_flag(s_ov_banner, LV_OBJ_FLAG_HIDDEN);
        strncpy(s_banner_agent_id, banner_ag->id, sizeof(s_banner_agent_id) - 1U);
        s_banner_agent_id[sizeof(s_banner_agent_id) - 1U] = '\0';
        lv_label_set_text_fmt(s_ov_banner_title, "APPROVAL: %s", banner_ag->name);
        lv_label_set_text(s_ov_banner_msg, banner_ag->msg);
        lv_obj_clear_flag(s_ov_banner, LV_OBJ_FLAG_HIDDEN);
        if (was_hidden) {
            buzzer_play(BUZZ_ALERT);
        }
    } else {
        lv_obj_add_flag(s_ov_banner, LV_OBJ_FLAG_HIDDEN);
    }

    /* Floating Notification Toast */
    if (st->notify_seq != s_last_notify_seq) {
        s_last_notify_seq = st->notify_seq;
        if (s_last_notify_seq > 0U) {
            lv_label_set_text_fmt(s_ov_toast_lbl, "%s: %s - %s",
                                  st->latest_notify.app,
                                  st->latest_notify.title,
                                  st->latest_notify.body);
            lv_obj_clear_flag(s_ov_toast, LV_OBJ_FLAG_HIDDEN);
            s_toast_hide_ms = now_ms + 3500U;
        }
    }
}

void ui_app_tick(uint32_t now_ms)
{
    uint32_t rev = app_state_get_rev();
    uint32_t sec = now_ms / 1000U;
    if (rev != s_last_rev || (s_tab == TAB_AGENTS && sec != s_last_sec)) {
        s_last_rev = rev;
        s_last_sec = sec;
        app_state_snapshot(&s_ui_snap);
        sync_ui_from_state(&s_ui_snap, now_ms);
    }

    if (s_ov_osd != NULL && !lv_obj_has_flag(s_ov_osd, LV_OBJ_FLAG_HIDDEN)) {
        if ((int32_t)(now_ms - s_osd_hide_ms) >= 0) {
            lv_obj_add_flag(s_ov_osd, LV_OBJ_FLAG_HIDDEN);
        }
    }

    if (s_ov_toast != NULL && !lv_obj_has_flag(s_ov_toast, LV_OBJ_FLAG_HIDDEN)) {
        if ((int32_t)(now_ms - s_toast_hide_ms) >= 0) {
            lv_obj_add_flag(s_ov_toast, LV_OBJ_FLAG_HIDDEN);
        }
    }
}
