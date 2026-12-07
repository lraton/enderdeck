#include "ui_app.h"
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

/* EnderDeck Obsidian Palette */
#define C_BG      lv_color_hex(0x0A0C10)
#define C_HUD     lv_color_hex(0x0D1016)
#define C_CARD    lv_color_hex(0x15181E)
#define C_CARD2   lv_color_hex(0x1E232B)
#define C_PRESS   lv_color_hex(0x262D38)
#define C_BORDER  lv_color_hex(0x242933)
#define C_TEXT    lv_color_hex(0xF1F5F9)
#define C_MUTED   lv_color_hex(0x64748B)
#define C_DOT_OFF lv_color_hex(0x334155)
#define C_GREEN   lv_color_hex(0x3FD975)
#define C_BLUE    lv_color_hex(0x38BDF8)
#define C_PURPLE  lv_color_hex(0xA78BFA)
#define C_AMBER   lv_color_hex(0xF59E0B)
#define C_RED     lv_color_hex(0xEF4444)

#define HUD_H       26
#define MOD_W       458
#define MOD_H       294
#define PAGE_H      272

typedef enum {
    MOD_DECK = 0,
    MOD_TELEMETRY,
    MOD_AUDIO,
    MOD_AGENTS,
    MOD_STORAGE,
    MOD_SETTINGS,
    MOD_COUNT
} ui_mod_t;

static uint8_t  s_cur_mod = MOD_DECK;
static uint8_t  s_deck_page = 0U;
static uint8_t  s_audio_page = 0U;
static uint8_t  s_agent_page = 0U;
static uint8_t  s_stor_page = 0U;
static uint8_t  s_set_page = 0U;

/* Touch swipe / tap guard state */
static bool     s_t_pressed = false;
static int16_t  s_t_x0 = 0;
static int16_t  s_t_y0 = 0;
static int16_t  s_t_xl = 0;
static int16_t  s_t_yl = 0;
static bool     s_t_moved = false;
static bool     s_t_long_fired = false;
static uint32_t s_t_down_ms = 0U;
static bool     s_slider_dragging = false;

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
static lv_style_t       s_st_transp;

/* Top Status Bar */
static lv_obj_t *s_hud_link_dot = NULL;
static lv_obj_t *s_hud_clock = NULL;
static lv_obj_t *s_hud_sub = NULL;
static lv_obj_t *s_hud_agent_lbl = NULL;
static lv_obj_t *s_hud_sys = NULL;
static lv_obj_t *s_hud_vol = NULL;
static lv_obj_t *s_hud_sd = NULL;
static lv_obj_t *s_hud_usb = NULL;

/* Module Containers & Right-Edge Rail */
static lv_obj_t *s_mods[MOD_COUNT] = {NULL};
static lv_obj_t *s_ver_dots[MOD_COUNT] = {NULL};

/* Module 0: Deck */
static lv_obj_t *s_deck_dots[DECK_PAGES] = {NULL};
static lv_obj_t *s_deck_btns[DECK_BTNS_PAGE] = {NULL};
static lv_obj_t *s_deck_icons[DECK_BTNS_PAGE] = {NULL};
static lv_obj_t *s_deck_lbls[DECK_BTNS_PAGE] = {NULL};

/* Module 1: Telemetry */
static lv_obj_t *s_tel_arcs[4] = {NULL};
static lv_obj_t *s_tel_vals[4] = {NULL};
static lv_obj_t *s_tel_subs[4] = {NULL};
static lv_obj_t *s_tel_net_dl = NULL;
static lv_obj_t *s_tel_net_ul = NULL;
static lv_obj_t *s_tel_chart = NULL;
static lv_chart_series_t *s_tel_ser_dl = NULL;
static lv_chart_series_t *s_tel_ser_ul = NULL;
static lv_obj_t *s_tel_disk_pct = NULL;
static lv_obj_t *s_tel_disk_bar = NULL;
static lv_obj_t *s_tel_uptime = NULL;
static lv_obj_t *s_tel_procs = NULL;

/* Module 2: Audio Mixer & Music */
static lv_obj_t *s_audio_p0 = NULL;
static lv_obj_t *s_audio_p1 = NULL;
static lv_obj_t *s_audio_dots[2] = {NULL};
static lv_obj_t *s_mix_vals[4] = {NULL};
static lv_obj_t *s_mix_slds[4] = {NULL};
static lv_obj_t *s_mix_mbtns[4] = {NULL};
static lv_obj_t *s_mus_title = NULL;
static lv_obj_t *s_mus_artist = NULL;
static lv_obj_t *s_mus_bar = NULL;
static lv_obj_t *s_mus_play_lbl = NULL;

/* Module 3: Agents */
static lv_obj_t *s_ag_card = NULL;
static lv_obj_t *s_ag_ascii = NULL;
static lv_obj_t *s_ag_title = NULL;
static lv_obj_t *s_ag_badge = NULL;
static lv_obj_t *s_ag_badge_lbl = NULL;
static lv_obj_t *s_ag_meta = NULL;
static lv_obj_t *s_ag_msg = NULL;
static lv_obj_t *s_ag_btn_ok = NULL;
static lv_obj_t *s_ag_btn_no = NULL;
static lv_obj_t *s_ag_dots[MAX_AGENTS] = {NULL};
static uint8_t   s_ag_slot_map[MAX_AGENTS] = {0};
static uint8_t   s_ag_cnt = 0U;

/* Module 4: Storage */
static lv_obj_t *s_stor_dots[2] = {NULL};
static lv_obj_t *s_stor_title = NULL;
static lv_obj_t *s_stor_badge = NULL;
static lv_obj_t *s_stor_badge_lbl = NULL;
static lv_obj_t *s_stor_list = NULL;

/* Module 5: Settings */
static lv_obj_t *s_set_p0 = NULL;
static lv_obj_t *s_set_p1 = NULL;
static lv_obj_t *s_set_dots[2] = {NULL};
static lv_obj_t *s_set_bl_lbl = NULL;
static lv_obj_t *s_set_bl_sld = NULL;
static lv_obj_t *s_set_knob_lbl = NULL;
static lv_obj_t *s_set_sw_bmaster = NULL;
static lv_obj_t *s_set_sw_btouch = NULL;
static lv_obj_t *s_set_sw_benc = NULL;
static lv_obj_t *s_set_sw_balert = NULL;
static lv_obj_t *s_set_sw_led = NULL;
static lv_obj_t *s_set_style_lbl = NULL;
static lv_obj_t *s_set_dim_lbl = NULL;
static lv_obj_t *s_set_baud_lbl = NULL;
static lv_obj_t *s_set_start_lbl = NULL;
static lv_obj_t *s_set_heap_lbl = NULL;

/* Overlays */
static lv_obj_t *s_ov_banner = NULL;
static lv_obj_t *s_ov_banner_title = NULL;
static lv_obj_t *s_ov_banner_msg = NULL;
static lv_obj_t *s_ov_osd = NULL;
static lv_obj_t *s_ov_osd_lbl = NULL;
static lv_obj_t *s_ov_osd_bar = NULL;
static lv_obj_t *s_ov_toast = NULL;
static lv_obj_t *s_ov_toast_lbl = NULL;
static lv_obj_t *s_ov_splash = NULL;
static lv_obj_t *s_splash_bar = NULL;
static lv_obj_t *s_splash_status = NULL;
static uint32_t  s_splash_start_ms = 0U;

#define SPLASH_DURATION_MS 1800U

/* User-provided ASCII art logos */
static const char s_ascii_claude[] =
    "#D97757   ================  #\n"
    "#D97757   ================  #\n"
    "#D97757   === ======== ===  #\n"
    "#D97757 ====================#\n"
    "#D97757   ================  #\n"
    "#D97757   ================  #\n"
    "#D97757     = ==    == =    #";

static const char s_ascii_antigravity[] =
    "#38BDF8       ==++      #\n"
    "#38BDF8      ==++++     #\n"
    "#4285F4     =+++++++    #\n"
    "#4285F4     ++++++++    #\n"
    "#3FD975    +++    +++   #\n"
    "#3FD975   +++      +++  #\n"
    "#3FD975  ++          ++ #";

static const char s_ascii_cursor[] =
    "#F1F5F9        @@@@       #\n"
    "#F1F5F9     @@@@@@@@@@    #\n"
    "#F1F5F9   @@@@@@@@@@@@@@  #\n"
    "#94A3B8  @@@            @ #\n"
    "#94A3B8  @@@@@@       @@@ #\n"
    "#F1F5F9  @@@@@@@@    @@@@ #\n"
    "#F1F5F9  @@@@@@@@   @@@@@ #\n"
    "#F1F5F9  @@@@@@@@  @@@@@@ #\n"
    "#94A3B8   @@@@@@@ @@@@@@  #\n"
    "#94A3B8     @@@@@ @@@@    #\n"
    "#F1F5F9        @@@@       #";

static const char s_ascii_copilot[] =
    "#A78BFA     @@@@@@@@@@@@    #\n"
    "#A78BFA   @@@@@@@@@@@@@@@@  #\n"
    "#58A6FF  @@@  @@@@@@@@  @@@ #\n"
    "#58A6FF @@@@  @@    @@  @@@@#\n"
    "#58A6FF @@@@  @@@@@@@@  @@@@#\n"
    "#A78BFA @@@@@          @@@@@#\n"
    "#58A6FF @@@@@  @@  @@  @@@@@#\n"
    "#58A6FF @@@@@  @@  @@  @@@@@#\n"
    "#A78BFA   @@@          @@@  #\n"
    "#A78BFA     @@@@@@@@@@@@    #";

static const char s_ascii_codex[] =
    "#3FD975     .--------.    #\n"
    "#3FD975    /  ______  \\   #\n"
    "#F1F5F9   |  / ____ \\  |  #\n"
    "#F1F5F9   | | | () | | |  #\n"
    "#F1F5F9   |  \\____/  | |  #\n"
    "#3FD975    \\  ______/  /  #\n"
    "#3FD975     '---------'   #";

static const char s_ascii_generic[] =
    "#64748B     .------.    #\n"
    "#64748B    /  o  o  \\   #\n"
    "#64748B   |    __    |  #\n"
    "#64748B    \\________/   #\n"
    "#64748B    /|      |\\   #\n"
    "#64748B     |______|    #";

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
    lv_style_set_pad_all(&s_st_btn, 0);

    lv_style_init(&s_st_btn_pr);
    lv_style_set_bg_color(&s_st_btn_pr, C_PRESS);
    lv_style_set_border_color(&s_st_btn_pr, C_GREEN);
    lv_style_set_border_width(&s_st_btn_pr, 2);

    lv_style_init(&s_st_transp);
    lv_style_set_bg_opa(&s_st_transp, LV_OPA_TRANSP);
    lv_style_set_border_width(&s_st_transp, 0);
    lv_style_set_pad_all(&s_st_transp, 0);
    lv_style_set_shadow_width(&s_st_transp, 0);
}

static void apply_ui_style(uint8_t style)
{
    if (style == 1U) {
        lv_style_set_bg_color(&s_st_card, lv_color_hex(0x13161C));
        lv_style_set_bg_opa(&s_st_card, LV_OPA_COVER);
        lv_style_set_border_color(&s_st_card, lv_color_hex(0x1F2530));
        lv_style_set_border_width(&s_st_card, 1);
        lv_style_set_radius(&s_st_btn, 4);
    } else if (style == 2U) {
        lv_style_set_bg_color(&s_st_card, C_BG);
        lv_style_set_bg_opa(&s_st_card, LV_OPA_TRANSP);
        lv_style_set_border_width(&s_st_card, 0);
        lv_style_set_radius(&s_st_btn, 2);
    } else {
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

static lv_obj_t *make_transp_box(lv_obj_t *parent, int16_t x, int16_t y, int16_t w, int16_t h)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_add_style(o, &s_st_transp, 0);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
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
        lv_label_set_text_static(l, txt);
        lv_obj_set_style_text_font(l, &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(l, C_TEXT, 0);
        lv_obj_center(l);
    }
    return b;
}

static void slider_drag_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_PRESSED) {
        s_slider_dragging = true;
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        s_slider_dragging = false;
    }
}

static void attach_slider_guard(lv_obj_t *sld)
{
    lv_obj_add_event_cb(sld, slider_drag_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(sld, slider_drag_cb, LV_EVENT_RELEASED, NULL);
    lv_obj_add_event_cb(sld, slider_drag_cb, LV_EVENT_PRESS_LOST, NULL);
}

static void update_ver_rail(void)
{
    for (uint8_t i = 0; i < MOD_COUNT; i++) {
        if (s_ver_dots[i] == NULL) { continue; }
        bool act = (i == s_cur_mod);
        lv_obj_set_size(s_ver_dots[i], 6, act ? 22 : 6);
        lv_obj_set_style_bg_color(s_ver_dots[i], act ? C_GREEN : C_DOT_OFF, 0);
        lv_obj_center(s_ver_dots[i]);
    }
}

static void update_hor_dots(lv_obj_t **dots, uint8_t count, uint8_t active)
{
    for (uint8_t i = 0; i < count; i++) {
        if (dots[i] == NULL) { continue; }
        bool act = (i == active);
        lv_obj_set_size(dots[i], act ? 20 : 6, 6);
        lv_obj_set_style_bg_color(dots[i], act ? C_GREEN : C_DOT_OFF, 0);
    }
}

static void set_audio_page(uint8_t pg)
{
    s_audio_page = (pg != 0U) ? 1U : 0U;
    if (s_audio_page == 0U) {
        lv_obj_clear_flag(s_audio_p0, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_audio_p1, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(s_audio_p0, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(s_audio_p1, LV_OBJ_FLAG_HIDDEN);
    }
    update_hor_dots(s_audio_dots, 2U, s_audio_page);
    s_last_rev = 0U;
}

static void set_settings_page(uint8_t pg)
{
    s_set_page = (pg != 0U) ? 1U : 0U;
    if (s_set_page == 0U) {
        lv_obj_clear_flag(s_set_p0, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_set_p1, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(s_set_p0, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(s_set_p1, LV_OBJ_FLAG_HIDDEN);
    }
    update_hor_dots(s_set_dots, 2U, s_set_page);
    s_last_rev = 0U;
}

static void set_mod_hor_page(ui_mod_t mod, uint8_t pg)
{
    if (mod == MOD_DECK) {
        s_deck_page = (pg % DECK_PAGES);
        update_hor_dots(s_deck_dots, DECK_PAGES, s_deck_page);
        s_last_rev = 0U;
    } else if (mod == MOD_AUDIO) {
        set_audio_page(pg);
    } else if (mod == MOD_AGENTS) {
        if (s_ag_cnt > 0U) {
            s_agent_page = (pg % s_ag_cnt);
            update_hor_dots(s_ag_dots, s_ag_cnt, s_agent_page);
            s_last_rev = 0U;
        }
    } else if (mod == MOD_STORAGE) {
        s_stor_page = (pg != 0U) ? 1U : 0U;
        update_hor_dots(s_stor_dots, 2U, s_stor_page);
        s_last_rev = 0U;
    } else if (mod == MOD_SETTINGS) {
        set_settings_page(pg);
    }
}

static void jump_to_module(ui_mod_t mod)
{
    if (mod >= MOD_COUNT) { return; }
    s_cur_mod = (uint8_t)mod;
    for (uint8_t i = 0; i < MOD_COUNT; i++) {
        if (s_mods[i] == NULL) { continue; }
        if (i == s_cur_mod) { lv_obj_clear_flag(s_mods[i], LV_OBJ_FLAG_HIDDEN); }
        else                { lv_obj_add_flag(s_mods[i], LV_OBJ_FLAG_HIDDEN); }
    }
    update_ver_rail();
    s_last_rev = 0U;
}

void ui_app_on_touch(bool pressed, int16_t x, int16_t y)
{
    if (s_ov_splash != NULL) {
        s_t_pressed = false;
        s_t_moved = false;
        return;
    }

    if (pressed) {
        if (!s_t_pressed) {
            s_t_pressed = true;
            s_t_x0 = x;
            s_t_y0 = y;
            s_t_xl = x;
            s_t_yl = y;
            s_t_moved = false;
            s_t_long_fired = false;
            s_t_down_ms = HAL_GetTick();
        } else {
            s_t_xl = x;
            s_t_yl = y;
            if (!s_slider_dragging) {
                int16_t adx = (x > s_t_x0) ? (x - s_t_x0) : (s_t_x0 - x);
                int16_t ady = (y > s_t_y0) ? (y - s_t_y0) : (s_t_y0 - y);
                if (adx > 16 || ady > 16) {
                    s_t_moved = true;
                } else if (!s_t_long_fired && (HAL_GetTick() - s_t_down_ms) >= 450U) {
                    s_t_long_fired = true;
                }
            }
        }
        return;
    }

    if (!s_t_pressed) { return; }
    s_t_pressed = false;

    if (s_slider_dragging || s_t_long_fired) {
        s_t_moved = false;
        return;
    }

    int16_t dx = s_t_xl - s_t_x0;
    int16_t dy = s_t_yl - s_t_y0;
    int16_t adx = (dx >= 0) ? dx : -dx;
    int16_t ady = (dy >= 0) ? dy : -dy;

    /* Responsive dominant-axis swipe: 24 px min, 1.3x ratio */
    if (adx >= 24 && (adx * 10) >= (ady * 13)) {
        uint8_t cnt = 1U, cur = 0U;
        if (s_cur_mod == MOD_DECK)          { cnt = DECK_PAGES; cur = s_deck_page; }
        else if (s_cur_mod == MOD_AUDIO)    { cnt = 2U;         cur = s_audio_page; }
        else if (s_cur_mod == MOD_AGENTS)   { cnt = s_ag_cnt;   cur = s_agent_page; }
        else if (s_cur_mod == MOD_STORAGE)  { cnt = 2U;         cur = s_stor_page; }
        else if (s_cur_mod == MOD_SETTINGS) { cnt = 2U;         cur = s_set_page; }

        if (cnt > 1U) {
            int8_t step = (dx < 0) ? 1 : -1;
            uint8_t next = (uint8_t)(((int16_t)cur + step + (int16_t)cnt) % (int16_t)cnt);
            buzzer_play(BUZZ_TOUCH);
            set_mod_hor_page((ui_mod_t)s_cur_mod, next);
        }
    } else if (ady >= 24 && (ady * 10) >= (adx * 13)) {
        int8_t step = (dy < 0) ? 1 : -1;
        uint8_t next = (uint8_t)(((int16_t)s_cur_mod + step + (int16_t)MOD_COUNT) % (int16_t)MOD_COUNT);
        buzzer_play(BUZZ_TOUCH);
        jump_to_module((ui_mod_t)next);
    }
}

static void ver_dot_cb(lv_event_t *e)
{
    if (s_t_moved || s_t_long_fired) { return; }
    uint32_t m = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    if (m < MOD_COUNT) {
        buzzer_play(BUZZ_TOUCH);
        jump_to_module((ui_mod_t)m);
    }
}

static void hor_dot_cb(lv_event_t *e)
{
    if (s_t_moved) { return; }
    uint32_t packed = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    uint8_t mod = (uint8_t)(packed >> 8);
    uint8_t pg  = (uint8_t)(packed & 0xFFU);
    buzzer_play(BUZZ_TOUCH);
    set_mod_hor_page((ui_mod_t)mod, pg);
}

static void build_hor_dots(lv_obj_t *mod_parent, ui_mod_t mod,
                           lv_obj_t **dots_out, uint8_t dot_count)
{
    lv_obj_t *bar = make_transp_box(mod_parent, 0, PAGE_H + 1, MOD_W, 20);
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(bar, 4, 0);

    for (uint8_t i = 0; i < dot_count; i++) {
        lv_obj_t *hit = lv_btn_create(bar);
        lv_obj_add_style(hit, &s_st_transp, 0);
        lv_obj_set_size(hit, 32, 20);
        uint32_t packed = ((uint32_t)mod << 8) | (uint32_t)i;
        lv_obj_add_event_cb(hit, hor_dot_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)packed);

        lv_obj_t *d = lv_obj_create(hit);
        lv_obj_set_size(d, (i == 0U) ? 20 : 6, 6);
        lv_obj_set_style_radius(d, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_border_width(d, 0, 0);
        lv_obj_set_style_bg_color(d, (i == 0U) ? C_GREEN : C_DOT_OFF, 0);
        lv_obj_clear_flag(d, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_center(d);
        dots_out[i] = d;
    }
}

/* HUD callbacks */
static void hud_agent_cb(lv_event_t *e) { (void)e; if (s_t_moved) { return; } buzzer_play(BUZZ_TOUCH); jump_to_module(MOD_AGENTS); }
static void hud_vol_cb(lv_event_t *e)   { (void)e; if (s_t_moved) { return; } buzzer_play(BUZZ_TOUCH); jump_to_module(MOD_AUDIO); }
static void hud_stor_cb(lv_event_t *e)  { (void)e; if (s_t_moved) { return; } buzzer_play(BUZZ_TOUCH); jump_to_module(MOD_STORAGE); }

/* Deck icon mapper */
static const char *deck_icon_for_id(const char *id)
{
    if (strcmp(id, "browser") == 0)    { return LV_SYMBOL_WIFI; }
    if (strcmp(id, "terminal") == 0)   { return LV_SYMBOL_KEYBOARD; }
    if (strcmp(id, "files") == 0)      { return LV_SYMBOL_DIRECTORY; }
    if (strcmp(id, "editor") == 0)     { return LV_SYMBOL_EDIT; }
    if (strcmp(id, "vscode") == 0)     { return LV_SYMBOL_EDIT; }
    if (strcmp(id, "mail") == 0)       { return LV_SYMBOL_ENVELOPE; }
    if (strcmp(id, "music") == 0)      { return LV_SYMBOL_AUDIO; }
    if (strcmp(id, "spotify") == 0)    { return LV_SYMBOL_AUDIO; }
    if (strcmp(id, "calc") == 0)       { return LV_SYMBOL_LIST; }
    if (strcmp(id, "settings") == 0)   { return LV_SYMBOL_SETTINGS; }
    if (strcmp(id, "git_sync") == 0)   { return LV_SYMBOL_REFRESH; }
    if (strcmp(id, "docker") == 0)     { return LV_SYMBOL_DRIVE; }
    if (strcmp(id, "build") == 0)      { return LV_SYMBOL_CHARGE; }
    if (strcmp(id, "tests") == 0)      { return LV_SYMBOL_OK; }
    if (strcmp(id, "obs_rec") == 0)    { return LV_SYMBOL_VIDEO; }
    if (strcmp(id, "mic_mute") == 0)   { return LV_SYMBOL_MUTE; }
    if (strcmp(id, "screenshot") == 0) { return LV_SYMBOL_IMAGE; }
    if (strcmp(id, "lock_pc") == 0)    { return LV_SYMBOL_POWER; }
    return LV_SYMBOL_PLAY;
}

static void deck_btn_long_cb(lv_event_t *e)
{
    if (s_t_moved) { return; }
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    uint8_t pg = s_deck_page;
    if (pg >= DECK_PAGES || idx >= DECK_BTNS_PAGE) { return; }

    s_t_long_fired = true;
    app_state_snapshot(&s_ui_snap);
    buzzer_play(BUZZ_ENCODER);
    protocol_send_btn(s_ui_snap.deck[pg][idx].id, "long");
    led_flash_feedback(167, 139, 250, 220U);
}

static void deck_btn_cb(lv_event_t *e)
{
    if (s_t_moved || s_t_long_fired) { return; }
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    uint8_t pg = s_deck_page;
    if (pg >= DECK_PAGES || idx >= DECK_BTNS_PAGE) { return; }

    app_state_snapshot(&s_ui_snap);
    const char *id = s_ui_snap.deck[pg][idx].id;
    buzzer_play(BUZZ_TOUCH);
    protocol_send_btn(id, "click");
    app_state_toggle_deck_btn(pg, (uint8_t)idx);
    led_flash_feedback(63, 217, 117, 160U);

    if (!s_ui_snap.pc_connected) {
        if (strcmp(id, "settings") == 0) {
            jump_to_module(MOD_SETTINGS);
        } else if (strcmp(id, "music") == 0) {
            jump_to_module(MOD_AUDIO);
            set_audio_page(1U);
        } else if (strcmp(id, "files") == 0) {
            jump_to_module(MOD_STORAGE);
        }
    }
}

/* Mixer & Media callbacks */
static void mix_sld_cb(lv_event_t *e)
{
    uint32_t ch = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    if (ch >= 4U) { return; }
    lv_obj_t *s = lv_event_get_target(e);
    uint8_t v = (uint8_t)lv_slider_get_value(s);
    app_state_snapshot(&s_ui_snap);
    if (v == s_ui_snap.vol_ch[ch] && !s_ui_snap.mute_ch[ch]) {
        return;
    }
    app_state_set_mixer_ch((uint8_t)ch, v, false);
    protocol_send_mix((uint8_t)ch, v, false);
}

static void mix_mute_cb(lv_event_t *e)
{
    if (s_t_moved) { return; }
    uint32_t ch = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    if (ch >= 4U) { return; }
    buzzer_play(BUZZ_TOUCH);
    app_state_snapshot(&s_ui_snap);
    bool next_m = !s_ui_snap.mute_ch[ch];
    app_state_set_mixer_ch((uint8_t)ch, s_ui_snap.vol_ch[ch], next_m);
    protocol_send_mix((uint8_t)ch, s_ui_snap.vol_ch[ch], next_m);
}

static void media_btn_cb(lv_event_t *e)
{
    if (s_t_moved) { return; }
    const char *cmd = (const char *)lv_event_get_user_data(e);
    buzzer_play(BUZZ_TOUCH);
    if (strcmp(cmd, "play") == 0) { app_state_toggle_play(); }
    protocol_send_media(cmd);
}

/* Agent resolution */
static void resolve_agent_action(const char *id, bool confirm)
{
    uint32_t now = HAL_GetTick();
    app_state_resolve_agent(id, confirm, now);
    protocol_send_agent_resp(id, confirm);
    if (confirm) {
        buzzer_play(BUZZ_CONFIRM);
        led_flash_feedback(63, 217, 117, 400U);
    } else {
        buzzer_play(BUZZ_DENY);
        led_flash_feedback(239, 68, 68, 400U);
    }
    lv_obj_add_flag(s_ov_banner, LV_OBJ_FLAG_HIDDEN);
}

static void banner_ok_cb(lv_event_t *e) { (void)e; resolve_agent_action(s_banner_agent_id, true); }
static void banner_no_cb(lv_event_t *e) { (void)e; resolve_agent_action(s_banner_agent_id, false); }
static void banner_later_cb(lv_event_t *e)
{
    (void)e;
    buzzer_play(BUZZ_TOUCH);
    app_state_dismiss_agent_banner(s_banner_agent_id);
    lv_obj_add_flag(s_ov_banner, LV_OBJ_FLAG_HIDDEN);
}

static void ag_ok_cb(lv_event_t *e)
{
    (void)e;
    if (s_t_moved) { return; }
    app_state_snapshot(&s_ui_snap);
    if (s_agent_page < s_ag_cnt) {
        resolve_agent_action(s_ui_snap.agents[s_ag_slot_map[s_agent_page]].id, true);
    }
}

static void ag_no_cb(lv_event_t *e)
{
    (void)e;
    if (s_t_moved) { return; }
    app_state_snapshot(&s_ui_snap);
    if (s_agent_page < s_ag_cnt) {
        resolve_agent_action(s_ui_snap.agents[s_ag_slot_map[s_agent_page]].id, false);
    }
}

/* Storage callback */
static void stor_refresh_cb(lv_event_t *e)
{
    (void)e;
    if (s_t_moved) { return; }
    buzzer_play(BUZZ_TOUCH);
    storage_mgr_request_refresh();
}

/* Settings callbacks */
static void set_bl_cb(lv_event_t *e)
{
    lv_obj_t *s = lv_event_get_target(e);
    uint8_t v = (uint8_t)lv_slider_get_value(s);
    app_state_set_brightness(v);
    lcd_set_backlight(v);
    if (s_cfg_save_cb != NULL) { s_cfg_save_cb(); }
}

static void set_knob_cb(lv_event_t *e)
{
    (void)e;
    if (s_t_moved) { return; }
    app_state_toggle_enc_mode();
    buzzer_play(BUZZ_TOUCH);
    if (s_cfg_save_cb != NULL) { s_cfg_save_cb(); }
}

static void set_sw_cb(lv_event_t *e)
{
    (void)e;
    bool bm  = lv_obj_has_state(s_set_sw_bmaster, LV_STATE_CHECKED);
    bool bt  = lv_obj_has_state(s_set_sw_btouch,  LV_STATE_CHECKED);
    bool be  = lv_obj_has_state(s_set_sw_benc,    LV_STATE_CHECKED);
    bool ba  = lv_obj_has_state(s_set_sw_balert,  LV_STATE_CHECKED);

    /* LED state comes from app state, never from a possibly-unsynced widget */
    app_state_snapshot(&s_ui_snap);
    app_state_set_device_settings(s_ui_snap.led_enabled, s_ui_snap.led_test, bm, bt, be, ba);
    buzzer_set_config(bm, bt, be, ba);
    if (s_cfg_save_cb != NULL) { s_cfg_save_cb(); }
    buzzer_play(BUZZ_TOUCH);
}

static void set_led_sw_cb(lv_event_t *e)
{
    (void)e;
    bool led = lv_obj_has_state(s_set_sw_led, LV_STATE_CHECKED);
    app_state_snapshot(&s_ui_snap);
    app_state_set_device_settings(led, s_ui_snap.led_test,
                                  s_ui_snap.beep_master, s_ui_snap.beep_touch,
                                  s_ui_snap.beep_encoder, s_ui_snap.beep_alert);
    led_set_enabled(led);
    if (s_cfg_save_cb != NULL) { s_cfg_save_cb(); }
    buzzer_play(BUZZ_TOUCH);
}

static void set_style_cb(lv_event_t *e)
{
    (void)e;
    if (s_t_moved) { return; }
    buzzer_play(BUZZ_TOUCH);
    app_state_snapshot(&s_ui_snap);
    uint8_t next = (uint8_t)((s_ui_snap.ui_style + 1U) % 3U);
    app_state_set_appearance_and_power(next, s_ui_snap.dim_timeout_idx, s_ui_snap.baud_idx);
    apply_ui_style(next);
    if (s_cfg_save_cb != NULL) { s_cfg_save_cb(); }
}

static void set_dim_cb(lv_event_t *e)
{
    (void)e;
    if (s_t_moved) { return; }
    buzzer_play(BUZZ_TOUCH);
    app_state_snapshot(&s_ui_snap);
    uint8_t next = (uint8_t)((s_ui_snap.dim_timeout_idx + 1U) % 4U);
    app_state_set_appearance_and_power(s_ui_snap.ui_style, next, s_ui_snap.baud_idx);
    if (s_cfg_save_cb != NULL) { s_cfg_save_cb(); }
}

static void set_baud_cb(lv_event_t *e)
{
    (void)e;
    if (s_t_moved) { return; }
    buzzer_play(BUZZ_TOUCH);
    app_state_snapshot(&s_ui_snap);
    uint8_t next = (uint8_t)((s_ui_snap.baud_idx + 1U) % 2U);
    app_state_set_appearance_and_power(s_ui_snap.ui_style, s_ui_snap.dim_timeout_idx, next);
    serial_init(next == 1U ? 230400UL : 115200UL);
    if (s_cfg_save_cb != NULL) { s_cfg_save_cb(); }
}

static void set_cal_cb(lv_event_t *e)
{
    (void)e;
    if (s_t_moved) { return; }
    buzzer_play(BUZZ_TOUCH);
    if (s_cal_cb != NULL) { s_cal_cb(); }
}

typedef struct {
    uint8_t mod;
    uint8_t page;
    const char *label;
} start_preset_t;

static const start_preset_t s_start_presets[10] = {
    { MOD_DECK,      0U, "Start: Deck P1" },
    { MOD_DECK,      1U, "Start: Deck P2" },
    { MOD_TELEMETRY, 0U, "Start: Telemetry" },
    { MOD_AUDIO,     0U, "Start: Audio Mix" },
    { MOD_AUDIO,     1U, "Start: Audio Media" },
    { MOD_AGENTS,    0U, "Start: Agents" },
    { MOD_STORAGE,   0U, "Start: Storage SD" },
    { MOD_STORAGE,   1U, "Start: Storage USB" },
    { MOD_SETTINGS,  0U, "Start: Settings P1" },
    { MOD_SETTINGS,  1U, "Start: Settings P2" }
};

static uint8_t find_start_preset_idx(uint8_t mod, uint8_t page)
{
    for (uint8_t i = 0U; i < 10U; i++) {
        if (s_start_presets[i].mod == mod && s_start_presets[i].page == page) {
            return i;
        }
    }
    for (uint8_t i = 0U; i < 10U; i++) {
        if (s_start_presets[i].mod == mod) {
            return i;
        }
    }
    return 0U;
}

static void set_start_cb(lv_event_t *e)
{
    (void)e;
    if (s_t_moved) { return; }
    buzzer_play(BUZZ_TOUCH);
    app_state_snapshot(&s_ui_snap);
    uint8_t idx = (uint8_t)((find_start_preset_idx(s_ui_snap.start_mod, s_ui_snap.start_page) + 1U) % 10U);
    app_state_set_start_mod(s_start_presets[idx].mod);
    app_state_set_start_page(s_start_presets[idx].page);
    if (s_cfg_save_cb != NULL) { s_cfg_save_cb(); }
}

static void build_hud(lv_obj_t *scr)
{
    lv_obj_t *hud = lv_obj_create(scr);
    lv_obj_set_pos(hud, 0, 0);
    lv_obj_set_size(hud, LCD_WIDTH, HUD_H);
    lv_obj_set_style_bg_color(hud, C_HUD, 0);
    lv_obj_set_style_border_color(hud, C_CARD2, 0);
    lv_obj_set_style_border_width(hud, 1, 0);
    lv_obj_set_style_border_side(hud, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_radius(hud, 0, 0);
    lv_obj_set_style_pad_all(hud, 0, 0);
    lv_obj_clear_flag(hud, LV_OBJ_FLAG_SCROLLABLE);

    s_hud_link_dot = lv_obj_create(hud);
    lv_obj_set_pos(s_hud_link_dot, 7, 9);
    lv_obj_set_size(s_hud_link_dot, 7, 7);
    lv_obj_set_style_radius(s_hud_link_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(s_hud_link_dot, 0, 0);
    lv_obj_set_style_pad_all(s_hud_link_dot, 0, 0);
    lv_obj_set_style_bg_color(s_hud_link_dot, C_MUTED, 0);
    lv_obj_clear_flag(s_hud_link_dot, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    s_hud_clock = lv_label_create(hud);
    lv_obj_set_pos(s_hud_clock, 19, 4);
    lv_obj_set_style_text_font(s_hud_clock, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(s_hud_clock, C_TEXT, 0);

    s_hud_sub = lv_label_create(hud);
    lv_obj_set_pos(s_hud_sub, 65, 5);
    lv_obj_set_style_text_font(s_hud_sub, &lv_font_montserrat_12, 0);

    lv_obj_t *ag_btn = lv_btn_create(hud);
    lv_obj_add_style(ag_btn, &s_st_transp, 0);
    lv_obj_set_pos(ag_btn, 182, 2);
    lv_obj_set_size(ag_btn, 88, 21);
    lv_obj_add_event_cb(ag_btn, hud_agent_cb, LV_EVENT_CLICKED, NULL);
    s_hud_agent_lbl = lv_label_create(ag_btn);
    lv_obj_set_style_text_font(s_hud_agent_lbl, &lv_font_montserrat_12, 0);
    lv_obj_center(s_hud_agent_lbl);

    s_hud_sys = lv_label_create(hud);
    lv_obj_set_pos(s_hud_sys, 274, 5);
    lv_obj_set_style_text_font(s_hud_sys, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(s_hud_sys, C_MUTED, 0);

    lv_obj_t *vol_btn = lv_btn_create(hud);
    lv_obj_add_style(vol_btn, &s_st_transp, 0);
    lv_obj_set_pos(vol_btn, 366, 2);
    lv_obj_set_size(vol_btn, 54, 21);
    lv_obj_add_event_cb(vol_btn, hud_vol_cb, LV_EVENT_CLICKED, NULL);
    s_hud_vol = lv_label_create(vol_btn);
    lv_obj_set_style_text_font(s_hud_vol, &lv_font_montserrat_12, 0);
    lv_obj_center(s_hud_vol);

    lv_obj_t *st_btn = lv_btn_create(hud);
    lv_obj_add_style(st_btn, &s_st_transp, 0);
    lv_obj_set_pos(st_btn, 422, 2);
    lv_obj_set_size(st_btn, 54, 21);
    lv_obj_add_event_cb(st_btn, hud_stor_cb, LV_EVENT_CLICKED, NULL);

    s_hud_sd = lv_label_create(st_btn);
    lv_label_set_text_static(s_hud_sd, "SD");
    lv_obj_set_style_text_font(s_hud_sd, &lv_font_montserrat_12, 0);
    lv_obj_set_pos(s_hud_sd, 2, 3);

    s_hud_usb = lv_label_create(st_btn);
    lv_label_set_text_static(s_hud_usb, "USB");
    lv_obj_set_style_text_font(s_hud_usb, &lv_font_montserrat_12, 0);
    lv_obj_set_pos(s_hud_usb, 24, 3);
}

static void build_ver_rail(lv_obj_t *scr)
{
    lv_obj_t *rail = make_transp_box(scr, MOD_W, HUD_H, LCD_WIDTH - MOD_W, MOD_H);

    int16_t start_y = (MOD_H - (MOD_COUNT * 28)) / 2;
    for (uint8_t i = 0; i < MOD_COUNT; i++) {
        lv_obj_t *hit = lv_btn_create(rail);
        lv_obj_add_style(hit, &s_st_transp, 0);
        lv_obj_set_pos(hit, 0, (int16_t)(start_y + i * 28));
        lv_obj_set_size(hit, LCD_WIDTH - MOD_W, 28);
        lv_obj_add_event_cb(hit, ver_dot_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)i);

        s_ver_dots[i] = lv_obj_create(hit);
        lv_obj_set_size(s_ver_dots[i], 6, (i == 0U) ? 22 : 6);
        lv_obj_set_style_radius(s_ver_dots[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_border_width(s_ver_dots[i], 0, 0);
        lv_obj_set_style_bg_color(s_ver_dots[i], (i == 0U) ? C_GREEN : C_DOT_OFF, 0);
        lv_obj_clear_flag(s_ver_dots[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_center(s_ver_dots[i]);
    }
}

static void build_mod_deck(lv_obj_t *mod)
{
    for (uint8_t i = 0; i < DECK_BTNS_PAGE; i++) {
        int16_t bx = (int16_t)(7 + (i % 4U) * 112);
        int16_t by = (int16_t)(6 + (i / 4U) * 132);

        lv_obj_t *b = make_btn(mod, bx, by, 106, 126, C_CARD, C_BORDER,
                               NULL, deck_btn_cb, (void *)(uintptr_t)i);
        lv_obj_add_event_cb(b, deck_btn_long_cb, LV_EVENT_LONG_PRESSED, (void *)(uintptr_t)i);
        s_deck_btns[i] = b;

        lv_obj_t *ico = lv_label_create(b);
        lv_obj_set_style_text_font(ico, &lv_font_montserrat_16, 0);
        lv_obj_align(ico, LV_ALIGN_CENTER, 0, -14);
        s_deck_icons[i] = ico;

        lv_obj_t *lbl = lv_label_create(b);
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(lbl, C_TEXT, 0);
        lv_obj_align(lbl, LV_ALIGN_CENTER, 0, 20);
        s_deck_lbls[i] = lbl;
    }

    build_hor_dots(mod, MOD_DECK, s_deck_dots, DECK_PAGES);
}

static void build_mod_telemetry(lv_obj_t *mod)
{
    static const char *names[4] = { "CPU", "RAM", "GPU", "TEMP" };
    static const char *units[4] = { "%", "%", "%", "C" };
    static const char *subs[4]  = { "STM / PC", "Memory", "Graphics", "Core" };
    const lv_color_t cols[4]    = { C_GREEN, C_BLUE, C_PURPLE, C_AMBER };

    for (uint8_t i = 0; i < 4U; i++) {
        lv_obj_t *card = lv_obj_create(mod);
        lv_obj_set_pos(card, (int16_t)(7 + i * 112), 6);
        lv_obj_set_size(card, 106, 128);
        style_card(card, 10);

        lv_obj_t *arc = lv_arc_create(card);
        lv_obj_set_size(arc, 74, 74);
        lv_obj_align(arc, LV_ALIGN_TOP_MID, 0, 8);
        lv_arc_set_rotation(arc, 270);
        lv_arc_set_bg_angles(arc, 0, 360);
        lv_arc_set_range(arc, 0, 100);
        lv_obj_set_style_arc_color(arc, C_CARD2, LV_PART_MAIN);
        lv_obj_set_style_arc_color(arc, cols[i], LV_PART_INDICATOR);
        lv_obj_set_style_arc_width(arc, 7, LV_PART_MAIN);
        lv_obj_set_style_arc_width(arc, 7, LV_PART_INDICATOR);
        lv_obj_remove_style(arc, NULL, LV_PART_KNOB);
        lv_obj_clear_flag(arc, LV_OBJ_FLAG_CLICKABLE);
        s_tel_arcs[i] = arc;

        s_tel_vals[i] = lv_label_create(arc);
        lv_obj_set_style_text_font(s_tel_vals[i], &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(s_tel_vals[i], C_TEXT, 0);
        lv_obj_align(s_tel_vals[i], LV_ALIGN_CENTER, 0, -5);

        lv_obj_t *u = lv_label_create(arc);
        lv_label_set_text_static(u, units[i]);
        lv_obj_set_style_text_font(u, &lv_font_montserrat_12, 0);
        lv_obj_set_style_text_color(u, C_MUTED, 0);
        lv_obj_align(u, LV_ALIGN_CENTER, 0, 12);

        lv_obj_t *nl = lv_label_create(card);
        lv_label_set_text_static(nl, names[i]);
        lv_obj_set_style_text_font(nl, &lv_font_montserrat_12, 0);
        lv_obj_set_style_text_color(nl, C_TEXT, 0);
        lv_obj_align(nl, LV_ALIGN_BOTTOM_MID, 0, -20);

        s_tel_subs[i] = lv_label_create(card);
        lv_label_set_text_static(s_tel_subs[i], subs[i]);
        lv_obj_set_style_text_font(s_tel_subs[i], &lv_font_montserrat_12, 0);
        lv_obj_set_style_text_color(s_tel_subs[i], C_MUTED, 0);
        lv_obj_align(s_tel_subs[i], LV_ALIGN_BOTTOM_MID, 0, -6);
    }

    /* Bottom Left: Network Chart */
    lv_obj_t *net = lv_obj_create(mod);
    lv_obj_set_pos(net, 7, 142);
    lv_obj_set_size(net, 298, 144);
    style_card(net, 10);

    lv_obj_t *nh = lv_label_create(net);
    lv_label_set_text_static(nh, "NETWORK");
    lv_obj_set_style_text_font(nh, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(nh, C_MUTED, 0);
    lv_obj_set_pos(nh, 10, 8);

    s_tel_net_dl = lv_label_create(net);
    lv_obj_set_style_text_font(s_tel_net_dl, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(s_tel_net_dl, C_GREEN, 0);
    lv_obj_set_pos(s_tel_net_dl, 134, 8);

    s_tel_net_ul = lv_label_create(net);
    lv_obj_set_style_text_font(s_tel_net_ul, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(s_tel_net_ul, C_BLUE, 0);
    lv_obj_set_pos(s_tel_net_ul, 216, 8);

    s_tel_chart = lv_chart_create(net);
    lv_obj_set_pos(s_tel_chart, 8, 28);
    lv_obj_set_size(s_tel_chart, 282, 108);
    lv_chart_set_type(s_tel_chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(s_tel_chart, 16);
    lv_chart_set_range(s_tel_chart, LV_CHART_AXIS_PRIMARY_Y, 0, 100);
    lv_chart_set_div_line_count(s_tel_chart, 3, 4);
    lv_obj_set_style_bg_color(s_tel_chart, C_HUD, 0);
    lv_obj_set_style_border_width(s_tel_chart, 0, 0);
    lv_obj_set_style_line_color(s_tel_chart, C_BORDER, LV_PART_MAIN);
    lv_obj_set_style_size(s_tel_chart, 0, LV_PART_INDICATOR);
    lv_obj_set_style_line_width(s_tel_chart, 2, LV_PART_ITEMS);
    s_tel_ser_dl = lv_chart_add_series(s_tel_chart, C_GREEN, LV_CHART_AXIS_PRIMARY_Y);
    s_tel_ser_ul = lv_chart_add_series(s_tel_chart, C_BLUE,  LV_CHART_AXIS_PRIMARY_Y);

    static const lv_coord_t seed_dl[16] = { 65, 58, 42, 34, 32, 46, 62, 74, 74, 62, 46, 30, 28, 16, 16, 12 };
    static const lv_coord_t seed_ul[16] = { 34, 34, 16, 16, 16, 34, 34, 52, 52, 52, 52, 52, 74, 74, 52, 74 };
    for (uint8_t i = 0; i < 16U; i++) {
        lv_chart_set_next_value(s_tel_chart, s_tel_ser_dl, seed_dl[i]);
        lv_chart_set_next_value(s_tel_chart, s_tel_ser_ul, seed_ul[i]);
    }

    /* Bottom Right: Disk & Uptime */
    lv_obj_t *dsk = lv_obj_create(mod);
    lv_obj_set_pos(dsk, 313, 142);
    lv_obj_set_size(dsk, 138, 144);
    style_card(dsk, 10);

    lv_obj_t *dh = lv_label_create(dsk);
    lv_label_set_text_static(dh, "DISK");
    lv_obj_set_style_text_font(dh, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(dh, C_MUTED, 0);
    lv_obj_set_pos(dh, 10, 8);

    s_tel_disk_pct = lv_label_create(dsk);
    lv_obj_set_style_text_font(s_tel_disk_pct, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(s_tel_disk_pct, C_TEXT, 0);
    lv_obj_set_pos(s_tel_disk_pct, 92, 7);

    s_tel_disk_bar = lv_bar_create(dsk);
    lv_obj_set_pos(s_tel_disk_bar, 10, 30);
    lv_obj_set_size(s_tel_disk_bar, 118, 8);
    lv_bar_set_range(s_tel_disk_bar, 0, 100);
    lv_obj_set_style_bg_color(s_tel_disk_bar, C_CARD2, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_tel_disk_bar, C_AMBER, LV_PART_INDICATOR);

    lv_obj_t *uh = lv_label_create(dsk);
    lv_label_set_text_static(uh, "UPTIME");
    lv_obj_set_style_text_font(uh, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(uh, C_MUTED, 0);
    lv_obj_set_pos(uh, 10, 62);

    s_tel_uptime = lv_label_create(dsk);
    lv_obj_set_style_text_font(s_tel_uptime, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(s_tel_uptime, C_TEXT, 0);
    lv_obj_set_pos(s_tel_uptime, 10, 78);

    s_tel_procs = lv_label_create(dsk);
    lv_obj_set_style_text_font(s_tel_procs, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(s_tel_procs, C_MUTED, 0);
    lv_obj_set_pos(s_tel_procs, 10, 114);
}

static void build_mod_audio(lv_obj_t *mod)
{
    /* Page 0: 4 Vertical Audio Faders */
    s_audio_p0 = make_transp_box(mod, 0, 0, MOD_W, PAGE_H);

    static const char *ch_names[4] = { "MASTER", "MIC", "HEADSET", "MUSIC" };
    static const char *ch_icos[4]  = { LV_SYMBOL_VOLUME_MAX, LV_SYMBOL_CALL, LV_SYMBOL_BELL, LV_SYMBOL_AUDIO };

    for (uint8_t i = 0; i < 4U; i++) {
        lv_obj_t *card = lv_obj_create(s_audio_p0);
        lv_obj_set_pos(card, (int16_t)(7 + i * 112), 6);
        lv_obj_set_size(card, 106, 260);
        style_card(card, 10);

        lv_obj_t *hdr = lv_label_create(card);
        lv_label_set_text_static(hdr, ch_names[i]);
        lv_obj_set_style_text_font(hdr, &lv_font_montserrat_12, 0);
        lv_obj_set_style_text_color(hdr, C_MUTED, 0);
        lv_obj_align(hdr, LV_ALIGN_TOP_MID, 0, 8);

        s_mix_vals[i] = lv_label_create(card);
        lv_obj_set_style_text_font(s_mix_vals[i], &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(s_mix_vals[i], C_TEXT, 0);
        lv_obj_align(s_mix_vals[i], LV_ALIGN_TOP_MID, 0, 26);

        lv_obj_t *sld = lv_slider_create(card);
        lv_obj_set_size(sld, 10, 150);
        lv_obj_align(sld, LV_ALIGN_TOP_MID, 0, 56);
        lv_slider_set_range(sld, 0, 100);
        lv_obj_set_style_bg_color(sld, lv_color_hex(0xCBD5E1), LV_PART_MAIN);
        lv_obj_set_style_bg_color(sld, C_GREEN, LV_PART_INDICATOR);
        lv_obj_set_style_bg_color(sld, C_MUTED, LV_PART_KNOB);
        lv_obj_set_style_border_color(sld, C_TEXT, LV_PART_KNOB);
        lv_obj_set_style_border_width(sld, 2, LV_PART_KNOB);
        lv_obj_set_style_pad_all(sld, 7, LV_PART_KNOB);
        lv_obj_add_event_cb(sld, mix_sld_cb, LV_EVENT_VALUE_CHANGED, (void *)(uintptr_t)i);
        attach_slider_guard(sld);
        s_mix_slds[i] = sld;

        lv_obj_t *mb = make_btn(card, 34, 222, 38, 28, C_CARD2, C_BORDER,
                                ch_icos[i], mix_mute_cb, (void *)(uintptr_t)i);
        lv_obj_set_style_radius(mb, 8, 0);
        s_mix_mbtns[i] = mb;
    }

    /* Page 1: Music Player */
    s_audio_p1 = make_transp_box(mod, 0, 0, MOD_W, PAGE_H);
    lv_obj_add_flag(s_audio_p1, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *mc = lv_obj_create(s_audio_p1);
    lv_obj_set_pos(mc, 7, 6);
    lv_obj_set_size(mc, 444, 260);
    style_card(mc, 12);

    lv_obj_t *art = lv_obj_create(mc);
    lv_obj_set_pos(art, 18, 20);
    lv_obj_set_size(art, 74, 74);
    lv_obj_set_style_bg_color(art, C_CARD2, 0);
    lv_obj_set_style_border_color(art, C_GREEN, 0);
    lv_obj_set_style_border_width(art, 1, 0);
    lv_obj_set_style_radius(art, 12, 0);
    lv_obj_clear_flag(art, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *art_ico = lv_label_create(art);
    lv_label_set_text_static(art_ico, LV_SYMBOL_AUDIO);
    lv_obj_set_style_text_font(art_ico, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(art_ico, C_GREEN, 0);
    lv_obj_center(art_ico);

    lv_obj_t *np_hdr = lv_label_create(mc);
    lv_label_set_text_static(np_hdr, "NOW PLAYING");
    lv_obj_set_style_text_font(np_hdr, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(np_hdr, C_GREEN, 0);
    lv_obj_set_pos(np_hdr, 108, 22);

    s_mus_title = lv_label_create(mc);
    lv_obj_set_pos(s_mus_title, 108, 42);
    lv_obj_set_width(s_mus_title, 320);
    lv_label_set_long_mode(s_mus_title, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(s_mus_title, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(s_mus_title, C_TEXT, 0);

    s_mus_artist = lv_label_create(mc);
    lv_obj_set_pos(s_mus_artist, 108, 68);
    lv_obj_set_style_text_font(s_mus_artist, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(s_mus_artist, C_MUTED, 0);

    s_mus_bar = lv_bar_create(mc);
    lv_obj_set_pos(s_mus_bar, 18, 118);
    lv_obj_set_size(s_mus_bar, 408, 8);
    lv_bar_set_range(s_mus_bar, 0, 100);
    lv_obj_set_style_bg_color(s_mus_bar, C_CARD2, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_mus_bar, C_GREEN, LV_PART_INDICATOR);

    (void)make_btn(mc, 18,  156, 96,  66, C_CARD2, C_BORDER, LV_SYMBOL_PREV, media_btn_cb, (void *)"prev");
    lv_obj_t *pb = make_btn(mc, 126, 156, 118, 66, C_GREEN, C_GREEN, NULL, media_btn_cb, (void *)"play");
    s_mus_play_lbl = lv_label_create(pb);
    lv_obj_set_style_text_font(s_mus_play_lbl, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(s_mus_play_lbl, C_BG, 0);
    lv_obj_center(s_mus_play_lbl);
    (void)make_btn(mc, 256, 156, 96,  66, C_CARD2, C_BORDER, LV_SYMBOL_NEXT, media_btn_cb, (void *)"next");
    (void)make_btn(mc, 364, 156, 62,  66, C_CARD2, C_BORDER, LV_SYMBOL_MUTE, mix_mute_cb, (void *)0);

    build_hor_dots(mod, MOD_AUDIO, s_audio_dots, 2U);
}

static void build_mod_agents(lv_obj_t *mod)
{
    /* Unified single-card terminal view */
    s_ag_card = lv_obj_create(mod);
    lv_obj_set_pos(s_ag_card, 7, 6);
    lv_obj_set_size(s_ag_card, 444, 260);
    style_card(s_ag_card, 12);
    lv_obj_set_style_bg_color(s_ag_card, C_HUD, 0);

    /* Terminal top bar */
    lv_obj_t *hdr = lv_obj_create(s_ag_card);
    lv_obj_set_pos(hdr, 0, 0);
    lv_obj_set_size(hdr, 444, 34);
    lv_obj_set_style_bg_color(hdr, C_CARD, 0);
    lv_obj_set_style_border_color(hdr, C_BORDER, 0);
    lv_obj_set_style_border_width(hdr, 1, 0);
    lv_obj_set_style_border_side(hdr, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_radius(hdr, 0, 0);
    lv_obj_set_style_pad_all(hdr, 0, 0);
    lv_obj_clear_flag(hdr, LV_OBJ_FLAG_SCROLLABLE);

    s_ag_title = lv_label_create(hdr);
    lv_obj_set_pos(s_ag_title, 14, 8);
    lv_obj_set_style_text_font(s_ag_title, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(s_ag_title, C_TEXT, 0);

    s_ag_badge = lv_obj_create(hdr);
    lv_obj_set_pos(s_ag_badge, 346, 6);
    lv_obj_set_size(s_ag_badge, 86, 22);
    lv_obj_set_style_border_width(s_ag_badge, 0, 0);
    lv_obj_set_style_radius(s_ag_badge, 11, 0);
    lv_obj_clear_flag(s_ag_badge, LV_OBJ_FLAG_SCROLLABLE);
    s_ag_badge_lbl = lv_label_create(s_ag_badge);
    lv_obj_set_style_text_font(s_ag_badge_lbl, &lv_font_montserrat_12, 0);
    lv_obj_center(s_ag_badge_lbl);

    /* Left: ASCII art inside the same terminal */
    s_ag_ascii = lv_label_create(s_ag_card);
    lv_label_set_recolor(s_ag_ascii, true);
    lv_obj_set_style_text_font(s_ag_ascii, &lv_font_unscii_8, 0);
    lv_obj_set_style_text_line_space(s_ag_ascii, 2, 0);
    lv_obj_set_pos(s_ag_ascii, 14, 52);

    /* Right: Neofetch metadata + command log inside the same terminal */
    s_ag_meta = lv_label_create(s_ag_card);
    lv_obj_set_pos(s_ag_meta, 196, 48);
    lv_obj_set_width(s_ag_meta, 236);
    lv_obj_set_style_text_font(s_ag_meta, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(s_ag_meta, C_MUTED, 0);

    s_ag_msg = lv_label_create(s_ag_card);
    lv_obj_set_pos(s_ag_msg, 196, 108);
    lv_obj_set_width(s_ag_msg, 236);
    lv_label_set_long_mode(s_ag_msg, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(s_ag_msg, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(s_ag_msg, C_TEXT, 0);

    s_ag_btn_ok = make_btn(s_ag_card, 196, 204, 112, 42, C_GREEN, C_GREEN,
                           "CONFIRM", ag_ok_cb, NULL);
    lv_obj_set_style_text_color(lv_obj_get_child(s_ag_btn_ok, 0), C_BG, 0);

    s_ag_btn_no = make_btn(s_ag_card, 318, 204, 112, 42, C_RED, C_RED,
                           "DENY", ag_no_cb, NULL);

    build_hor_dots(mod, MOD_AGENTS, s_ag_dots, MAX_AGENTS);
}

static void build_mod_storage(lv_obj_t *mod)
{
    lv_obj_t *card = lv_obj_create(mod);
    lv_obj_set_pos(card, 7, 6);
    lv_obj_set_size(card, 444, 260);
    style_card(card, 12);

    s_stor_title = lv_label_create(card);
    lv_obj_set_style_text_font(s_stor_title, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(s_stor_title, C_TEXT, 0);
    lv_obj_set_pos(s_stor_title, 14, 12);

    s_stor_badge = lv_obj_create(card);
    lv_obj_set_pos(s_stor_badge, 170, 11);
    lv_obj_set_size(s_stor_badge, 152, 22);
    lv_obj_set_style_border_width(s_stor_badge, 0, 0);
    lv_obj_set_style_radius(s_stor_badge, 11, 0);
    lv_obj_clear_flag(s_stor_badge, LV_OBJ_FLAG_SCROLLABLE);
    s_stor_badge_lbl = lv_label_create(s_stor_badge);
    lv_obj_set_style_text_font(s_stor_badge_lbl, &lv_font_montserrat_12, 0);
    lv_obj_center(s_stor_badge_lbl);

    (void)make_btn(card, 338, 8, 92, 28, C_CARD2, C_BORDER, "Refresh", stor_refresh_cb, NULL);

    lv_obj_t *term = lv_obj_create(card);
    lv_obj_set_pos(term, 12, 46);
    lv_obj_set_size(term, 420, 202);
    lv_obj_set_style_bg_color(term, C_HUD, 0);
    lv_obj_set_style_border_color(term, C_BORDER, 0);
    lv_obj_set_style_border_width(term, 1, 0);
    lv_obj_set_style_radius(term, 8, 0);
    lv_obj_clear_flag(term, LV_OBJ_FLAG_SCROLLABLE);

    s_stor_list = lv_label_create(term);
    lv_obj_set_pos(s_stor_list, 12, 12);
    lv_obj_set_width(s_stor_list, 396);
    lv_obj_set_style_text_font(s_stor_list, &lv_font_unscii_8, 0);
    lv_obj_set_style_text_line_space(s_stor_list, 7, 0);
    lv_obj_set_style_text_color(s_stor_list, C_TEXT, 0);

    build_hor_dots(mod, MOD_STORAGE, s_stor_dots, 2U);
}

static lv_obj_t *make_set_sw_row(lv_obj_t *parent, int16_t x, int16_t y, const char *txt)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_label_set_text_static(l, txt);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(l, C_TEXT, 0);
    lv_obj_set_pos(l, x, (int16_t)(y + 6));

    lv_obj_t *sw = lv_switch_create(parent);
    lv_obj_set_pos(sw, (int16_t)(x + 142), y);
    lv_obj_set_style_bg_color(sw, C_CARD2, LV_PART_MAIN);
    lv_obj_set_style_bg_color(sw, C_GREEN, LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_add_event_cb(sw, set_sw_cb, LV_EVENT_VALUE_CHANGED, NULL);
    return sw;
}

static void build_mod_settings(lv_obj_t *mod)
{
    /* Page 0: Display & Buzzer */
    s_set_p0 = make_transp_box(mod, 0, 0, MOD_W, PAGE_H);

    lv_obj_t *c1 = lv_obj_create(s_set_p0);
    lv_obj_set_pos(c1, 7, 6);
    lv_obj_set_size(c1, 218, 260);
    style_card(c1, 12);

    lv_obj_t *h1 = lv_label_create(c1);
    lv_label_set_text_static(h1, "DISPLAY & KNOB");
    lv_obj_set_style_text_font(h1, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(h1, C_MUTED, 0);
    lv_obj_set_pos(h1, 14, 12);

    s_set_bl_lbl = lv_label_create(c1);
    lv_obj_set_pos(s_set_bl_lbl, 14, 42);
    lv_obj_set_style_text_font(s_set_bl_lbl, &lv_font_montserrat_14, 0);

    s_set_bl_sld = lv_slider_create(c1);
    lv_obj_set_pos(s_set_bl_sld, 14, 72);
    lv_obj_set_size(s_set_bl_sld, 190, 14);
    lv_slider_set_range(s_set_bl_sld, 10, 100);
    lv_obj_set_style_bg_color(s_set_bl_sld, C_CARD2, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_set_bl_sld, C_AMBER, LV_PART_INDICATOR);
    lv_obj_add_event_cb(s_set_bl_sld, set_bl_cb, LV_EVENT_VALUE_CHANGED, NULL);
    attach_slider_guard(s_set_bl_sld);

    lv_obj_t *kb = make_btn(c1, 14, 114, 190, 42, C_CARD2, C_GREEN, NULL, set_knob_cb, NULL);
    s_set_knob_lbl = lv_label_create(kb);
    lv_obj_set_style_text_font(s_set_knob_lbl, &lv_font_montserrat_14, 0);
    lv_obj_center(s_set_knob_lbl);

    lv_obj_t *kh = lv_label_create(c1);
    lv_label_set_text_static(kh, "Hold knob: Vol <-> Bright\nShort press: Mute");
    lv_obj_set_style_text_font(kh, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(kh, C_MUTED, 0);
    lv_obj_set_pos(kh, 14, 174);

    lv_obj_t *c2 = lv_obj_create(s_set_p0);
    lv_obj_set_pos(c2, 233, 6);
    lv_obj_set_size(c2, 218, 260);
    style_card(c2, 12);

    lv_obj_t *h2 = lv_label_create(c2);
    lv_label_set_text_static(h2, "BUZZER CHIMES");
    lv_obj_set_style_text_font(h2, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(h2, C_MUTED, 0);
    lv_obj_set_pos(h2, 14, 12);

    s_set_sw_bmaster = make_set_sw_row(c2, 14, 46,  "Buzzer Master");
    s_set_sw_btouch  = make_set_sw_row(c2, 14, 92,  "Touch Click");
    s_set_sw_benc    = make_set_sw_row(c2, 14, 138, "Encoder Beep");
    s_set_sw_balert  = make_set_sw_row(c2, 14, 184, "Agent Alert");

    /* Page 1: System & Touch */
    s_set_p1 = make_transp_box(mod, 0, 0, MOD_W, PAGE_H);
    lv_obj_add_flag(s_set_p1, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *c3 = lv_obj_create(s_set_p1);
    lv_obj_set_pos(c3, 7, 6);
    lv_obj_set_size(c3, 218, 260);
    style_card(c3, 12);

    lv_obj_t *h3 = lv_label_create(c3);
    lv_label_set_text_static(h3, "APPEARANCE & SERIAL");
    lv_obj_set_style_text_font(h3, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(h3, C_MUTED, 0);
    lv_obj_set_pos(h3, 14, 12);

    lv_obj_t *sb = make_btn(c3, 14, 38, 190, 42, C_CARD2, C_PURPLE, NULL, set_style_cb, NULL);
    s_set_style_lbl = lv_label_create(sb);
    lv_obj_set_style_text_font(s_set_style_lbl, &lv_font_montserrat_14, 0);
    lv_obj_center(s_set_style_lbl);

    lv_obj_t *db = make_btn(c3, 14, 88, 190, 42, C_CARD2, C_AMBER, NULL, set_dim_cb, NULL);
    s_set_dim_lbl = lv_label_create(db);
    lv_obj_set_style_text_font(s_set_dim_lbl, &lv_font_montserrat_14, 0);
    lv_obj_center(s_set_dim_lbl);

    lv_obj_t *bb = make_btn(c3, 14, 138, 190, 42, C_CARD2, C_BORDER, NULL, set_baud_cb, NULL);
    s_set_baud_lbl = lv_label_create(bb);
    lv_obj_set_style_text_font(s_set_baud_lbl, &lv_font_montserrat_14, 0);
    lv_obj_center(s_set_baud_lbl);

    lv_obj_t *stb = make_btn(c3, 14, 188, 190, 42, C_CARD2, C_GREEN, NULL, set_start_cb, NULL);
    s_set_start_lbl = lv_label_create(stb);
    lv_obj_set_style_text_font(s_set_start_lbl, &lv_font_montserrat_14, 0);
    lv_obj_center(s_set_start_lbl);

    lv_obj_t *c4 = lv_obj_create(s_set_p1);
    lv_obj_set_pos(c4, 233, 6);
    lv_obj_set_size(c4, 218, 260);
    style_card(c4, 12);

    lv_obj_t *h4 = lv_label_create(c4);
    lv_label_set_text_static(h4, "HARDWARE & FLASH");
    lv_obj_set_style_text_font(h4, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(h4, C_MUTED, 0);
    lv_obj_set_pos(h4, 14, 12);

    s_set_sw_led = make_set_sw_row(c4, 14, 46, "Knob RGB LED");
    lv_obj_remove_event_cb(s_set_sw_led, set_sw_cb);
    lv_obj_add_event_cb(s_set_sw_led, set_led_sw_cb, LV_EVENT_VALUE_CHANGED, NULL);

    (void)make_btn(c4, 14, 104, 190, 52, C_CARD2, C_BLUE, "5-Pt Touch Calibrate", set_cal_cb, NULL);

    s_set_heap_lbl = lv_label_create(c4);
    lv_obj_set_style_text_font(s_set_heap_lbl, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(s_set_heap_lbl, C_MUTED, 0);
    lv_obj_set_pos(s_set_heap_lbl, 14, 174);

    build_hor_dots(mod, MOD_SETTINGS, s_set_dots, 2U);
}

static void build_overlays(lv_obj_t *scr)
{
    s_ov_banner = lv_obj_create(scr);
    lv_obj_set_pos(s_ov_banner, 20, 64);
    lv_obj_set_size(s_ov_banner, 440, 158);
    lv_obj_set_style_bg_color(s_ov_banner, C_HUD, 0);
    lv_obj_set_style_bg_opa(s_ov_banner, LV_OPA_90, 0);
    lv_obj_set_style_border_color(s_ov_banner, C_AMBER, 0);
    lv_obj_set_style_border_width(s_ov_banner, 2, 0);
    lv_obj_set_style_radius(s_ov_banner, 14, 0);
    lv_obj_clear_flag(s_ov_banner, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_ov_banner, LV_OBJ_FLAG_HIDDEN);

    s_ov_banner_title = lv_label_create(s_ov_banner);
    lv_obj_set_pos(s_ov_banner_title, 14, 10);
    lv_obj_set_style_text_font(s_ov_banner_title, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(s_ov_banner_title, C_AMBER, 0);

    s_ov_banner_msg = lv_label_create(s_ov_banner);
    lv_obj_set_pos(s_ov_banner_msg, 14, 38);
    lv_obj_set_width(s_ov_banner_msg, 412);
    lv_label_set_long_mode(s_ov_banner_msg, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(s_ov_banner_msg, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(s_ov_banner_msg, C_TEXT, 0);

    lv_obj_t *bok = make_btn(s_ov_banner, 14, 96, 144, 44, C_GREEN, C_GREEN, "CONFIRM", banner_ok_cb, NULL);
    lv_obj_set_style_text_color(lv_obj_get_child(bok, 0), C_BG, 0);
    (void)make_btn(s_ov_banner, 168, 96, 134, 44, C_RED, C_RED, "DENY", banner_no_cb, NULL);
    (void)make_btn(s_ov_banner, 312, 96, 114, 44, C_CARD2, C_BORDER, "Later", banner_later_cb, NULL);

    s_ov_osd = lv_obj_create(scr);
    lv_obj_set_size(s_ov_osd, 236, 56);
    lv_obj_align(s_ov_osd, LV_ALIGN_TOP_MID, 0, 34);
    lv_obj_set_style_bg_color(s_ov_osd, C_HUD, 0);
    lv_obj_set_style_bg_opa(s_ov_osd, LV_OPA_90, 0);
    lv_obj_set_style_border_color(s_ov_osd, C_GREEN, 0);
    lv_obj_set_style_border_width(s_ov_osd, 2, 0);
    lv_obj_set_style_radius(s_ov_osd, 12, 0);
    lv_obj_clear_flag(s_ov_osd, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_ov_osd, LV_OBJ_FLAG_HIDDEN);

    s_ov_osd_lbl = lv_label_create(s_ov_osd);
    lv_obj_set_style_text_font(s_ov_osd_lbl, &lv_font_montserrat_14, 0);
    lv_obj_align(s_ov_osd_lbl, LV_ALIGN_TOP_MID, 0, 6);

    s_ov_osd_bar = lv_bar_create(s_ov_osd);
    lv_obj_set_size(s_ov_osd_bar, 196, 8);
    lv_obj_align(s_ov_osd_bar, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_bar_set_range(s_ov_osd_bar, 0, 100);
    lv_obj_set_style_bg_color(s_ov_osd_bar, C_CARD2, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_ov_osd_bar, C_GREEN, LV_PART_INDICATOR);

    s_ov_toast = lv_obj_create(scr);
    lv_obj_set_pos(s_ov_toast, 30, 32);
    lv_obj_set_size(s_ov_toast, 420, 34);
    lv_obj_set_style_bg_color(s_ov_toast, C_CARD2, 0);
    lv_obj_set_style_bg_opa(s_ov_toast, LV_OPA_90, 0);
    lv_obj_set_style_border_color(s_ov_toast, C_BLUE, 0);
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

static void dismiss_splash(void)
{
    if (s_ov_splash != NULL) {
        lv_obj_del(s_ov_splash);
        s_ov_splash = NULL;
        s_splash_bar = NULL;
        s_splash_status = NULL;
    }
}

static void splash_click_cb(lv_event_t *e)
{
    (void)e;
    dismiss_splash();
}

static lv_obj_t *make_splash_rect(lv_obj_t *parent, lv_coord_t x, lv_coord_t y,
                                  lv_coord_t w, lv_coord_t h, lv_coord_t rad,
                                  lv_color_t col)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, col, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(o, 0, 0);
    lv_obj_set_style_radius(o, rad, 0);
    lv_obj_set_style_pad_all(o, 0, 0);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return o;
}

static void build_splash(lv_obj_t *scr, uint32_t now_ms)
{
    s_ov_splash = lv_obj_create(scr);
    lv_obj_set_pos(s_ov_splash, 0, 0);
    lv_obj_set_size(s_ov_splash, LCD_WIDTH, LCD_HEIGHT);
    lv_obj_set_style_bg_color(s_ov_splash, C_BG, 0);
    lv_obj_set_style_bg_opa(s_ov_splash, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_ov_splash, 0, 0);
    lv_obj_set_style_radius(s_ov_splash, 0, 0);
    lv_obj_set_style_pad_all(s_ov_splash, 0, 0);
    lv_obj_clear_flag(s_ov_splash, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_ov_splash, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_ov_splash, splash_click_cb, LV_EVENT_CLICKED, NULL);

    /* EnderDeck geometric monogram */
    lv_color_t brand_green = lv_color_hex(0x4ADE80);
    lv_obj_t *logo = lv_obj_create(s_ov_splash);
    lv_obj_set_size(logo, 88, 88);
    lv_obj_align(logo, LV_ALIGN_CENTER, 0, -62);
    lv_obj_set_style_bg_color(logo, brand_green, 0);
    lv_obj_set_style_bg_opa(logo, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(logo, 0, 0);
    lv_obj_set_style_radius(logo, 16, 0);
    lv_obj_set_style_pad_all(logo, 0, 0);
    lv_obj_clear_flag(logo, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    /* 'E' cutouts */
    (void)make_splash_rect(logo, 14, 18, 26, 11, 2, C_BG);
    (void)make_splash_rect(logo, 14, 38, 22, 11, 2, C_BG);
    (void)make_splash_rect(logo, 14, 58, 26, 11, 2, C_BG);

    /* 'D' cutout + inner green core */
    (void)make_splash_rect(logo, 46, 18, 28, 51, 24, C_BG);
    (void)make_splash_rect(logo, 46, 18, 12, 51, 0, C_BG);
    (void)make_splash_rect(logo, 54, 30, 12, 27, 12, brand_green);

    lv_obj_t *title = lv_label_create(s_ov_splash);
    lv_label_set_text_static(title, "ENDERDECK");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(title, C_TEXT, 0);
    lv_obj_set_style_text_letter_space(title, 5, 0);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, 12);

    lv_obj_t *tag = lv_label_create(s_ov_splash);
    lv_label_set_text_static(tag, "DESKTOP TELEMETRY  |  AI DECK");
    lv_obj_set_style_text_font(tag, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(tag, C_MUTED, 0);
    lv_obj_set_style_text_letter_space(tag, 1, 0);
    lv_obj_align(tag, LV_ALIGN_CENTER, 0, 36);

    s_splash_bar = lv_bar_create(s_ov_splash);
    lv_obj_set_size(s_splash_bar, 200, 6);
    lv_obj_align(s_splash_bar, LV_ALIGN_CENTER, 0, 68);
    lv_bar_set_range(s_splash_bar, 0, 100);
    lv_bar_set_value(s_splash_bar, 0, LV_ANIM_OFF);
    lv_obj_set_style_radius(s_splash_bar, 3, 0);
    lv_obj_set_style_radius(s_splash_bar, 3, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(s_splash_bar, C_CARD2, 0);
    lv_obj_set_style_bg_opa(s_splash_bar, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(s_splash_bar, C_GREEN, LV_PART_INDICATOR);

    s_splash_status = lv_label_create(s_ov_splash);
    lv_label_set_text_static(s_splash_status, "Initializing display & flash...");
    lv_obj_set_style_text_font(s_splash_status, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(s_splash_status, C_MUTED, 0);
    lv_obj_align(s_splash_status, LV_ALIGN_CENTER, 0, 88);

    lv_obj_t *foot = lv_label_create(s_ov_splash);
    lv_label_set_text_static(foot, "v" ENDERDECK_FW_VERSION "  |  TFT35 E3 V3.0");
    lv_obj_set_style_text_font(foot, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(foot, lv_color_hex(0x475569), 0);
    lv_obj_align(foot, LV_ALIGN_BOTTOM_MID, 0, -14);

    s_splash_start_ms = now_ms;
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

    build_hud(scr);
    build_ver_rail(scr);

    for (uint8_t i = 0; i < MOD_COUNT; i++) {
        s_mods[i] = make_transp_box(scr, 0, HUD_H, MOD_W, MOD_H);
    }

    build_mod_deck(s_mods[MOD_DECK]);
    build_mod_telemetry(s_mods[MOD_TELEMETRY]);
    build_mod_audio(s_mods[MOD_AUDIO]);
    build_mod_agents(s_mods[MOD_AGENTS]);
    build_mod_storage(s_mods[MOD_STORAGE]);
    build_mod_settings(s_mods[MOD_SETTINGS]);
    build_overlays(scr);

    uint8_t boot_mod = (s_ui_snap.start_mod < MOD_COUNT) ? s_ui_snap.start_mod : MOD_DECK;
    jump_to_module((ui_mod_t)boot_mod);
    set_mod_hor_page((ui_mod_t)boot_mod, s_ui_snap.start_page);
    build_splash(scr, HAL_GetTick());
    s_last_rev = 0U;
    ui_app_tick(HAL_GetTick());
}

void ui_app_show_osd(const char *title, uint8_t value, bool muted)
{
    if (s_ov_osd == NULL) { return; }
    if (muted) {
        lv_label_set_text_fmt(s_ov_osd_lbl, "%s: MUTED", title);
        lv_obj_set_style_border_color(s_ov_osd, C_RED, 0);
    } else {
        lv_label_set_text_fmt(s_ov_osd_lbl, "%s: %u%%", title, (unsigned)value);
        lv_obj_set_style_border_color(s_ov_osd, C_GREEN, 0);
    }
    lv_bar_set_value(s_ov_osd_bar, muted ? 0 : value, LV_ANIM_OFF);
    lv_obj_clear_flag(s_ov_osd, LV_OBJ_FLAG_HIDDEN);
    s_osd_hide_ms = HAL_GetTick() + 1500U;
}

static void sync_agents(const app_state_t *st, uint32_t now_ms)
{
    s_ag_cnt = 0U;
    for (uint8_t i = 0; i < MAX_AGENTS; i++) {
        if (st->agents[i].used) {
            s_ag_slot_map[s_ag_cnt++] = i;
        }
    }

    for (uint8_t i = 0; i < MAX_AGENTS; i++) {
        if (s_ag_dots[i] == NULL) { continue; }
        lv_obj_t *hit = lv_obj_get_parent(s_ag_dots[i]);
        if (i < s_ag_cnt) { lv_obj_clear_flag(hit, LV_OBJ_FLAG_HIDDEN); }
        else              { lv_obj_add_flag(hit, LV_OBJ_FLAG_HIDDEN); }
    }

    if (s_ag_cnt == 0U) {
        lv_label_set_text_static(s_ag_ascii, s_ascii_generic);
        lv_label_set_text_static(s_ag_title, "> enderdeck@agents ~");
        lv_obj_set_style_bg_color(s_ag_badge, C_CARD2, 0);
        lv_label_set_text_static(s_ag_badge_lbl, "IDLE");
        lv_obj_set_style_text_color(s_ag_badge_lbl, C_MUTED, 0);
        lv_label_set_text_static(s_ag_meta, "Status : Waiting for companion");
        lv_label_set_text_static(s_ag_msg, "$ connect RS232 to monitor AI agents");
        lv_obj_add_flag(s_ag_btn_ok, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_ag_btn_no, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_border_color(s_ag_card, C_BORDER, 0);
        return;
    }

    if (s_agent_page >= s_ag_cnt) { s_agent_page = 0U; }
    update_hor_dots(s_ag_dots, s_ag_cnt, s_agent_page);

    const agent_info_t *a = &st->agents[s_ag_slot_map[s_agent_page]];
    const char *ascii = s_ascii_generic;
    const char *brand = "agent";
    lv_color_t  bcol  = C_BORDER;

    if (a->kind == AGENT_KIND_ANTIGRAVITY) {
        ascii = s_ascii_antigravity; brand = "antigravity"; bcol = C_BLUE;
    } else if (a->kind == AGENT_KIND_CLAUDE) {
        ascii = s_ascii_claude; brand = "claude"; bcol = lv_color_hex(0xD97757);
    } else if (a->kind == AGENT_KIND_CODEX) {
        ascii = s_ascii_codex; brand = "codex"; bcol = C_GREEN;
    } else if (a->kind == AGENT_KIND_COPILOT) {
        ascii = s_ascii_copilot; brand = "copilot"; bcol = lv_color_hex(0x58A6FF);
    } else if (a->kind == AGENT_KIND_CURSOR) {
        ascii = s_ascii_cursor; brand = "cursor"; bcol = C_TEXT;
    }

    lv_label_set_text_static(s_ag_ascii, ascii);
    lv_label_set_text_fmt(s_ag_title, "> %s@%s", a->name, brand);

    const char *st_txt = "IDLE";
    lv_color_t  st_col = C_MUTED;
    if (a->state == AGENT_RUNNING)            { st_txt = "RUNNING"; st_col = C_GREEN; }
    else if (a->state == AGENT_WAIT_APPROVAL) { st_txt = "WAITING"; st_col = C_AMBER; }
    else if (a->state == AGENT_DONE)          { st_txt = "DONE";    st_col = C_BLUE; }
    else if (a->state == AGENT_ERROR)         { st_txt = "ERROR";   st_col = C_RED; }

    lv_obj_set_style_bg_color(s_ag_badge, st_col, 0);
    lv_label_set_text_static(s_ag_badge_lbl, st_txt);
    lv_obj_set_style_text_color(s_ag_badge_lbl, C_BG, 0);

    uint32_t up_s = (now_ms >= a->since_ms) ? ((now_ms - a->since_ms) / 1000U) : 0U;
    lv_label_set_text_fmt(s_ag_meta, "Model : %s\nUptime: %lus   ID: %s",
                          (a->model[0] != '\0') ? a->model : "default",
                          (unsigned long)up_s, a->id);
    lv_label_set_text_fmt(s_ag_msg, "$ %s", a->msg);

    if (a->state == AGENT_WAIT_APPROVAL) {
        lv_obj_clear_flag(s_ag_btn_ok, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(s_ag_btn_no, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_border_color(s_ag_card, C_AMBER, 0);
    } else {
        lv_obj_add_flag(s_ag_btn_ok, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_ag_btn_no, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_border_color(s_ag_card, bcol, 0);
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

    /* Top Status Bar */
    uint32_t sec = now_ms / 1000U;
    if (st->clock_hhmm[0] != '\0') {
        lv_label_set_text(s_hud_clock, st->clock_hhmm);
    } else {
        lv_label_set_text_fmt(s_hud_clock, "%02lu:%02lu",
                              (unsigned long)((sec / 60U) % 100U), (unsigned long)(sec % 60U));
    }

    if (st->clock_date[0] != '\0') {
        lv_label_set_text(s_hud_sub, st->clock_date);
        lv_obj_set_style_text_color(s_hud_sub, C_MUTED, 0);
    } else if (st->pc_connected) {
        lv_label_set_text_static(s_hud_sub, "LIVE");
        lv_obj_set_style_text_color(s_hud_sub, C_GREEN, 0);
    } else {
        lv_label_set_text_static(s_hud_sub, "OFFL");
        lv_obj_set_style_text_color(s_hud_sub, C_MUTED, 0);
    }

    if (wait_cnt > 0U) {
        lv_label_set_text_fmt(s_hud_agent_lbl, "%u wait!", (unsigned)wait_cnt);
        lv_obj_set_style_text_color(s_hud_agent_lbl, C_AMBER, 0);
    } else {
        lv_label_set_text_fmt(s_hud_agent_lbl, "%u active", (unsigned)run_cnt);
        lv_obj_set_style_text_color(s_hud_agent_lbl, (run_cnt > 0U) ? C_GREEN : C_MUTED, 0);
    }

    lv_label_set_text_fmt(s_hud_sys, "C %u%% R %u%%", (unsigned)st->sys.cpu, (unsigned)st->sys.ram);
    if (st->muted) {
        lv_label_set_text_static(s_hud_vol, "MUTE");
        lv_obj_set_style_text_color(s_hud_vol, C_RED, 0);
    } else {
        lv_label_set_text_fmt(s_hud_vol, "V %u", (unsigned)st->volume);
        lv_obj_set_style_text_color(s_hud_vol, C_TEXT, 0);
    }
    lv_obj_set_style_text_color(s_hud_sd,  st->sd_mounted  ? C_GREEN : C_MUTED, 0);
    lv_obj_set_style_text_color(s_hud_usb, st->usb_mounted ? C_GREEN : C_MUTED, 0);

    /* Active-module-only sync to avoid off-screen LVGL realloc churn */
    if (s_cur_mod == MOD_DECK) {
        for (uint8_t i = 0; i < DECK_BTNS_PAGE; i++) {
            const deck_btn_t *b = &st->deck[s_deck_page][i];
            lv_label_set_text_static(s_deck_icons[i], deck_icon_for_id(b->id));
            lv_obj_set_style_text_color(s_deck_icons[i], lv_color_hex(b->color), 0);
            lv_label_set_text(s_deck_lbls[i], b->label);
            lv_obj_set_style_border_color(s_deck_btns[i],
                                          b->active_toggle ? lv_color_hex(b->color) : C_BORDER, 0);
            lv_obj_set_style_border_width(s_deck_btns[i], b->active_toggle ? 2 : 1, 0);
        }
    } else if (s_cur_mod == MOD_TELEMETRY) {
        const uint8_t vals[4] = { st->sys.cpu, st->sys.ram, st->sys.gpu, st->sys.temp_c };
        for (uint8_t i = 0; i < 4U; i++) {
            uint8_t av = st->pc_connected ? ((vals[i] > 100U) ? 100U : vals[i]) : 0U;
            lv_arc_set_value(s_tel_arcs[i], av);
            if (!st->pc_connected) {
                lv_label_set_text_static(s_tel_vals[i], "--");
            } else {
                lv_label_set_text_fmt(s_tel_vals[i], "%u", (unsigned)vals[i]);
            }
        }
        lv_label_set_text_static(s_tel_subs[3], (st->sys.temp_c >= 80U) ? "Warm" : "Normal");
        lv_label_set_text_fmt(s_tel_net_dl, "DL %u MB/s", (unsigned)st->sys.net_rx_mbps);
        lv_label_set_text_fmt(s_tel_net_ul, "UL %u MB/s", (unsigned)st->sys.net_tx_mbps);

        if (st->pc_connected) {
            lv_coord_t dl_pt = (lv_coord_t)(st->sys.net_rx_mbps > 100U ? 100U : (st->sys.net_rx_mbps * 8U + 10U));
            lv_coord_t ul_pt = (lv_coord_t)(st->sys.net_tx_mbps > 100U ? 100U : (st->sys.net_tx_mbps * 8U + 10U));
            if (dl_pt > 100) { dl_pt = 100; }
            if (ul_pt > 100) { ul_pt = 100; }
            lv_chart_set_next_value(s_tel_chart, s_tel_ser_dl, dl_pt);
            lv_chart_set_next_value(s_tel_chart, s_tel_ser_ul, ul_pt);
        }

        lv_label_set_text_fmt(s_tel_disk_pct, "%u%%", (unsigned)st->sys.disk_pct);
        lv_bar_set_value(s_tel_disk_bar, st->sys.disk_pct, LV_ANIM_OFF);
        lv_label_set_text_fmt(s_tel_uptime, "%02lu:%02lu:%02lu",
                              (unsigned long)(sec / 3600U),
                              (unsigned long)((sec % 3600U) / 60U),
                              (unsigned long)(sec % 60U));
        lv_label_set_text_fmt(s_tel_procs, "PROCS  %u", (unsigned)st->sys.procs);
    } else if (s_cur_mod == MOD_AUDIO) {
        if (s_audio_page == 0U) {
            for (uint8_t i = 0; i < 4U; i++) {
                lv_slider_set_value(s_mix_slds[i], st->vol_ch[i], LV_ANIM_OFF);
                if (st->mute_ch[i]) {
                    lv_label_set_text_static(s_mix_vals[i], "MUTE");
                    lv_obj_set_style_text_color(s_mix_vals[i], C_RED, 0);
                    lv_obj_set_style_bg_color(s_mix_mbtns[i], C_RED, 0);
                    lv_obj_set_style_border_color(s_mix_mbtns[i], C_RED, 0);
                } else {
                    lv_label_set_text_fmt(s_mix_vals[i], "%u", (unsigned)st->vol_ch[i]);
                    lv_obj_set_style_text_color(s_mix_vals[i], C_TEXT, 0);
                    lv_obj_set_style_bg_color(s_mix_mbtns[i], C_CARD2, 0);
                    lv_obj_set_style_border_color(s_mix_mbtns[i], C_BORDER, 0);
                }
            }
        } else {
            lv_label_set_text(s_mus_title, st->track_title);
            lv_label_set_text(s_mus_artist, st->track_artist);
            lv_bar_set_value(s_mus_bar, st->track_pct, LV_ANIM_OFF);
            lv_label_set_text_static(s_mus_play_lbl, st->media_playing ? LV_SYMBOL_PAUSE : LV_SYMBOL_PLAY);
        }
    } else if (s_cur_mod == MOD_AGENTS) {
        sync_agents(st, now_ms);
    } else if (s_cur_mod == MOD_STORAGE) {
        uint8_t d = s_stor_page;
        lv_label_set_text_static(s_stor_title, (d == 0U) ? "SD CARD (0:)" : "USB FLASH (1:)");
        bool mounted = (d == 0U) ? st->sd_mounted : st->usb_mounted;
        uint8_t fcnt = (d == 0U) ? st->sd_count   : st->usb_count;
        const storage_entry_t *files = (d == 0U) ? st->sd_files : st->usb_files;

        if (!mounted) {
            lv_obj_set_style_bg_color(s_stor_badge, C_CARD2, 0);
            lv_label_set_text_static(s_stor_badge_lbl, "NOT INSERTED");
            lv_obj_set_style_text_color(s_stor_badge_lbl, C_MUTED, 0);
            lv_label_set_text_static(s_stor_list, "Insert FAT32 media to browse files\nor load DECK.TXT offline profile.");
        } else {
            lv_obj_set_style_bg_color(s_stor_badge, C_GREEN, 0);
            lv_label_set_text_static(s_stor_badge_lbl, "MOUNTED | R/O");
            lv_obj_set_style_text_color(s_stor_badge_lbl, C_BG, 0);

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
            lv_label_set_text(s_stor_list, list_buf);
        }
    } else if (s_cur_mod == MOD_SETTINGS) {
        if (s_set_page == 0U) {
            lv_slider_set_value(s_set_bl_sld, st->brightness, LV_ANIM_OFF);
            lv_label_set_text_fmt(s_set_bl_lbl, "Backlight: %u%%", (unsigned)st->brightness);
            lv_label_set_text_static(s_set_knob_lbl, (st->enc_mode == 0U) ? "Knob: Volume" : "Knob: Backlight");

            sync_sw(s_set_sw_bmaster, st->beep_master);
            sync_sw(s_set_sw_btouch,  st->beep_touch);
            sync_sw(s_set_sw_benc,    st->beep_encoder);
            sync_sw(s_set_sw_balert,  st->beep_alert);
        } else {
            sync_sw(s_set_sw_led, st->led_enabled);
            static const char *style_names[3] = { "Style: Rounded", "Style: Flat", "Style: Minimal" };
            static const char *dim_names[4]   = { "Auto-Dim: Off", "Auto-Dim: 60s", "Auto-Dim: 180s", "Auto-Dim: 300s" };
            uint8_t sp_idx = find_start_preset_idx(st->start_mod, st->start_page);
            lv_label_set_text_static(s_set_style_lbl, style_names[st->ui_style % 3U]);
            lv_label_set_text_static(s_set_dim_lbl,   dim_names[st->dim_timeout_idx % 4U]);
            lv_label_set_text_static(s_set_baud_lbl,  (st->baud_idx == 1U) ? "Serial: 230400" : "Serial: 115200");
            lv_label_set_text_static(s_set_start_lbl, s_start_presets[sp_idx].label);

            lv_mem_monitor_t mon;
            lv_mem_monitor(&mon);
            lv_label_set_text_fmt(s_set_heap_lbl, "EnderDeck v" ENDERDECK_FW_VERSION "\nHeap: %u%% (frag %u%%)\nSaved to W25Q64",
                                  (unsigned)mon.used_pct, (unsigned)mon.frag_pct);
        }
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
    if (rev != s_last_rev || sec != s_last_sec) {
        s_last_rev = rev;
        s_last_sec = sec;
        app_state_snapshot(&s_ui_snap);
        sync_ui_from_state(&s_ui_snap, now_ms);
    }

    static uint32_t s_last_dot_ms = 0U;
    if (s_hud_link_dot != NULL && (now_ms - s_last_dot_ms) >= 300U) {
        s_last_dot_ms = now_ms;
        if (s_ui_snap.pc_connected) {
            bool on = ((now_ms / 650U) & 1U) == 0U;
            lv_obj_set_style_bg_color(s_hud_link_dot, on ? C_GREEN : lv_color_hex(0x14532D), 0);
        } else {
            lv_obj_set_style_bg_color(s_hud_link_dot, lv_color_hex(0x6E242B), 0);
        }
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

    if (s_ov_splash != NULL) {
        uint32_t elapsed = now_ms - s_splash_start_ms;
        if (elapsed >= SPLASH_DURATION_MS) {
            dismiss_splash();
        } else {
            uint32_t pct = (elapsed * 100U) / SPLASH_DURATION_MS;
            if (s_splash_bar != NULL) {
                lv_bar_set_value(s_splash_bar, (int32_t)pct, LV_ANIM_OFF);
            }
            if (s_splash_status != NULL) {
                if (pct < 35U) {
                    lv_label_set_text_static(s_splash_status, "Initializing display & flash...");
                } else if (pct < 75U) {
                    lv_label_set_text_static(s_splash_status, "Starting RS232 telemetry bridge...");
                } else {
                    lv_label_set_text_static(s_splash_status, "Ready");
                }
            }
        }
    }
}
