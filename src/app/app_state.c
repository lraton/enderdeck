#include "app_state.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include <string.h>
#include <stdio.h>

static app_state_t s_state;
static SemaphoreHandle_t s_mutex = NULL;

static void lock(void)
{
    if (s_mutex != NULL) {
        (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
    }
}

static void unlock(void)
{
    if (s_mutex != NULL) {
        (void)xSemaphoreGive(s_mutex);
    }
}

static void str_copy(char *dst, size_t dst_sz, const char *src)
{
    if (dst_sz == 0U) { return; }
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }
    strncpy(dst, src, dst_sz - 1U);
    dst[dst_sz - 1U] = '\0';
}

void app_state_init(uint8_t initial_brightness)
{
    s_mutex = xSemaphoreCreateMutex();
    memset(&s_state, 0, sizeof(s_state));

    s_state.pc_connected    = false;
    s_state.sys.cpu         = 0U;
    s_state.sys.ram         = 0U;
    s_state.sys.gpu         = 0U;
    s_state.sys.temp_c      = 0U;
    s_state.sys.disk_pct    = 71U;
    s_state.sys.net_rx_mbps = 3U;
    s_state.sys.net_tx_mbps = 3U;
    s_state.sys.procs       = 312U;
    s_state.volume          = 70U;
    s_state.muted           = false;
    s_state.mic_muted       = false;
    s_state.media_playing   = true;
    s_state.vol_ch[0]       = 70U;
    s_state.vol_ch[1]       = 55U;
    s_state.vol_ch[2]       = 40U;
    s_state.vol_ch[3]       = 65U;
    s_state.mute_ch[0]      = false;
    s_state.mute_ch[1]      = false;
    s_state.mute_ch[2]      = false;
    s_state.mute_ch[3]      = true;
    str_copy(s_state.track_title, sizeof(s_state.track_title), "No Track Playing");
    str_copy(s_state.track_artist, sizeof(s_state.track_artist), "EnderDeck Media");
    s_state.track_pct       = 35U;
    str_copy(s_state.clock_hhmm, sizeof(s_state.clock_hhmm), "");
    str_copy(s_state.clock_date, sizeof(s_state.clock_date), "");
    s_state.brightness      = initial_brightness;
    s_state.enc_mode        = 0U;
    s_state.ui_style        = 0U;
    s_state.dim_timeout_idx = 0U;
    s_state.baud_idx        = 0U;
    s_state.start_mod       = 0U;
    s_state.start_page      = 0U;
    s_state.led_enabled     = true;
    s_state.led_test        = 0U;
    s_state.beep_master     = true;
    s_state.beep_touch      = true;
    s_state.beep_encoder    = true;
    s_state.beep_alert      = true;

    static const deck_btn_t def_p0[DECK_BTNS_PAGE] = {
        { "browser",    "Browser",    0x38BDF8, false },
        { "terminal",   "Terminal",   0x3FD975, false },
        { "files",      "Files",      0xF59E0B, false },
        { "editor",     "Editor",     0xA78BFA, false },
        { "mail",       "Mail",       0x38BDF8, false },
        { "music",      "Music",      0xEF4444, false },
        { "calc",       "Calc",       0xF59E0B, false },
        { "settings",   "Settings",   0x94A3B8, false }
    };
    static const deck_btn_t def_p1[DECK_BTNS_PAGE] = {
        { "git_sync",   "Git Sync",   0xF59E0B, false },
        { "docker",     "Docker",     0x38BDF8, false },
        { "build",      "Build",      0x3FD975, false },
        { "tests",      "Run Tests",  0xA78BFA, false },
        { "obs_rec",    "OBS Rec",    0xEF4444, false },
        { "mic_mute",   "Mic Mute",   0xEF4444, false },
        { "screenshot", "Snip",       0xF59E0B, false },
        { "lock_pc",    "Lock PC",    0x64748B, false }
    };

    memcpy(s_state.deck[0], def_p0, sizeof(def_p0));
    memcpy(s_state.deck[1], def_p1, sizeof(def_p1));

    str_copy(s_state.latest_notify.app, sizeof(s_state.latest_notify.app), "EnderDeck");
    str_copy(s_state.latest_notify.title, sizeof(s_state.latest_notify.title), "Ready for PC Link");
    str_copy(s_state.latest_notify.body, sizeof(s_state.latest_notify.body), "Connect USART2 @ 115200 baud");
    s_state.rev = 1U;
}

void app_state_snapshot(app_state_t *out)
{
    if (out == NULL) { return; }
    lock();
    *out = s_state;
    unlock();
}

uint32_t app_state_get_rev(void)
{
    lock();
    uint32_t r = s_state.rev;
    unlock();
    return r;
}

void app_state_mark_pc_rx(uint32_t now_ms)
{
    lock();
    s_state.last_hb_ms = now_ms;
    if (!s_state.pc_connected) {
        s_state.pc_connected = true;
        s_state.rev++;
    }
    unlock();
}

void app_state_check_pc_timeout(uint32_t now_ms, uint32_t timeout_ms)
{
    lock();
    if (s_state.pc_connected && (now_ms - s_state.last_hb_ms) > timeout_ms) {
        s_state.pc_connected = false;
        s_state.rev++;
    }
    unlock();
}

void app_state_set_sys(uint8_t cpu, uint8_t ram, uint8_t gpu, uint8_t temp_c)
{
    lock();
    s_state.sys.cpu    = (cpu > 100U) ? 100U : cpu;
    s_state.sys.ram    = (ram > 100U) ? 100U : ram;
    s_state.sys.gpu    = (gpu > 100U) ? 100U : gpu;
    s_state.sys.temp_c = temp_c;
    s_state.rev++;
    unlock();
}

void app_state_set_sys_ext(uint8_t disk_pct, uint16_t net_rx_mbps, uint16_t net_tx_mbps, uint16_t procs)
{
    lock();
    s_state.sys.disk_pct    = (disk_pct > 100U) ? 100U : disk_pct;
    s_state.sys.net_rx_mbps = net_rx_mbps;
    s_state.sys.net_tx_mbps = net_tx_mbps;
    s_state.sys.procs       = procs;
    s_state.rev++;
    unlock();
}

void app_state_set_vol(uint8_t vol, bool muted, bool mic_muted, bool playing)
{
    lock();
    s_state.volume        = (vol > 100U) ? 100U : vol;
    s_state.muted         = muted;
    s_state.mic_muted     = mic_muted;
    s_state.media_playing = playing;
    s_state.vol_ch[0]     = s_state.volume;
    s_state.mute_ch[0]    = muted;
    s_state.mute_ch[1]    = mic_muted;
    s_state.rev++;
    unlock();
}

void app_state_set_mixer_ch(uint8_t ch, uint8_t vol, bool muted)
{
    if (ch >= 4U) { return; }
    lock();
    uint8_t v = (vol > 100U) ? 100U : vol;
    s_state.vol_ch[ch]  = v;
    s_state.mute_ch[ch] = muted;
    if (ch == 0U) {
        s_state.volume = v;
        s_state.muted  = muted;
    } else if (ch == 1U) {
        s_state.mic_muted = muted;
    }
    s_state.rev++;
    unlock();
}

void app_state_set_track(const char *title, const char *artist, uint8_t pct)
{
    lock();
    if (title != NULL && title[0] != '\0')   { str_copy(s_state.track_title, sizeof(s_state.track_title), title); }
    if (artist != NULL && artist[0] != '\0') { str_copy(s_state.track_artist, sizeof(s_state.track_artist), artist); }
    s_state.track_pct = (pct > 100U) ? 100U : pct;
    s_state.rev++;
    unlock();
}

void app_state_set_clock(const char *hhmm, const char *date_str)
{
    lock();
    if (hhmm != NULL)     { str_copy(s_state.clock_hhmm, sizeof(s_state.clock_hhmm), hhmm); }
    if (date_str != NULL) { str_copy(s_state.clock_date, sizeof(s_state.clock_date), date_str); }
    s_state.rev++;
    unlock();
}

void app_state_adjust_volume(int16_t delta)
{
    lock();
    int16_t v = (int16_t)s_state.volume + delta;
    if (v < 0)   { v = 0; }
    if (v > 100) { v = 100; }
    s_state.volume = (uint8_t)v;
    s_state.vol_ch[0] = s_state.volume;
    if (v > 0 && s_state.muted) {
        s_state.muted = false;
        s_state.mute_ch[0] = false;
    }
    s_state.rev++;
    unlock();
}

void app_state_toggle_mute(void)
{
    lock();
    s_state.muted = !s_state.muted;
    s_state.mute_ch[0] = s_state.muted;
    s_state.rev++;
    unlock();
}

void app_state_toggle_mic(void)
{
    lock();
    s_state.mic_muted = !s_state.mic_muted;
    s_state.mute_ch[1] = s_state.mic_muted;
    s_state.rev++;
    unlock();
}

void app_state_toggle_play(void)
{
    lock();
    s_state.media_playing = !s_state.media_playing;
    s_state.rev++;
    unlock();
}

void app_state_set_brightness(uint8_t pct)
{
    lock();
    if (pct < 10U)  { pct = 10U; }
    if (pct > 100U) { pct = 100U; }
    s_state.brightness = pct;
    s_state.rev++;
    unlock();
}

void app_state_toggle_enc_mode(void)
{
    lock();
    s_state.enc_mode = (s_state.enc_mode == 0U) ? 1U : 0U;
    s_state.rev++;
    unlock();
}

void app_state_set_device_settings(bool led_en, uint8_t led_test,
                                   bool beep_master, bool beep_touch,
                                   bool beep_enc, bool beep_alert)
{
    lock();
    s_state.led_enabled  = led_en;
    s_state.led_test     = led_test;
    s_state.beep_master  = beep_master;
    s_state.beep_touch   = beep_touch;
    s_state.beep_encoder = beep_enc;
    s_state.beep_alert   = beep_alert;
    s_state.rev++;
    unlock();
}

void app_state_set_appearance_and_power(uint8_t ui_style, uint8_t dim_idx, uint8_t baud_idx)
{
    lock();
    s_state.ui_style        = (ui_style > 2U) ? 0U : ui_style;
    s_state.dim_timeout_idx = (dim_idx > 3U) ? 0U : dim_idx;
    s_state.baud_idx        = (baud_idx > 1U) ? 0U : baud_idx;
    s_state.rev++;
    unlock();
}

void app_state_set_start_mod(uint8_t mod)
{
    lock();
    s_state.start_mod = (mod >= 6U) ? 0U : mod;
    s_state.rev++;
    unlock();
}

void app_state_set_start_page(uint8_t page)
{
    lock();
    s_state.start_page = (page != 0U) ? 1U : 0U;
    s_state.rev++;
    unlock();
}

void app_state_set_media_playing(bool playing)
{
    lock();
    if (s_state.media_playing != playing) {
        s_state.media_playing = playing;
        s_state.rev++;
    }
    unlock();
}

void app_state_set_deck_btn(uint8_t page, uint8_t idx, const char *id,
                            const char *label, uint32_t color, bool toggle)
{
    if (page >= DECK_PAGES || idx >= DECK_BTNS_PAGE) { return; }
    lock();
    deck_btn_t *b = &s_state.deck[page][idx];
    if (id != NULL && id[0] != '\0')       { str_copy(b->id, sizeof(b->id), id); }
    if (label != NULL && label[0] != '\0') { str_copy(b->label, sizeof(b->label), label); }
    if (color != 0U)                       { b->color = color; }
    b->active_toggle = toggle;
    s_state.rev++;
    unlock();
}

void app_state_toggle_deck_btn(uint8_t page, uint8_t idx)
{
    if (page >= DECK_PAGES || idx >= DECK_BTNS_PAGE) { return; }
    lock();
    if (strcmp(s_state.deck[page][idx].id, "mic_mute") == 0 ||
        strcmp(s_state.deck[page][idx].id, "obs_rec") == 0) {
        s_state.deck[page][idx].active_toggle = !s_state.deck[page][idx].active_toggle;
        if (strcmp(s_state.deck[page][idx].id, "mic_mute") == 0) {
            s_state.mic_muted = s_state.deck[page][idx].active_toggle;
        }
        s_state.rev++;
    }
    unlock();
}

void app_state_upsert_agent(const char *id, const char *name, agent_kind_t kind,
                            const char *model, agent_state_t state,
                            const char *msg, uint32_t now_ms)
{
    if (id == NULL || id[0] == '\0') { return; }
    lock();

    int8_t slot = -1;
    int8_t free_slot = -1;
    for (int8_t i = 0; i < (int8_t)MAX_AGENTS; i++) {
        if (s_state.agents[i].used && strcmp(s_state.agents[i].id, id) == 0) {
            slot = i;
            break;
        }
        if (!s_state.agents[i].used && free_slot < 0) {
            free_slot = i;
        }
    }
    if (slot < 0) { slot = (free_slot >= 0) ? free_slot : 0; }

    agent_info_t *a = &s_state.agents[slot];
    bool state_changed = (!a->used || a->state != state);
    a->used = true;
    str_copy(a->id, sizeof(a->id), id);
    if (name != NULL && name[0] != '\0') {
        str_copy(a->name, sizeof(a->name), name);
    }
    if (kind != AGENT_KIND_GENERIC || !state_changed) {
        if (kind != AGENT_KIND_GENERIC) {
            a->kind = kind;
        }
    } else {
        a->kind = kind;
    }
    if (model != NULL && model[0] != '\0') {
        str_copy(a->model, sizeof(a->model), model);
    }
    a->state = state;
    if (msg != NULL) {
        str_copy(a->msg, sizeof(a->msg), msg);
    }
    if (state_changed) {
        a->since_ms = now_ms;
        a->banner_dismissed = false;
    }

    s_state.rev++;
    unlock();
}

void app_state_dismiss_agent_banner(const char *id)
{
    if (id == NULL) { return; }
    lock();
    for (uint8_t i = 0; i < MAX_AGENTS; i++) {
        if (s_state.agents[i].used && strcmp(s_state.agents[i].id, id) == 0) {
            s_state.agents[i].banner_dismissed = true;
            s_state.rev++;
            break;
        }
    }
    unlock();
}

void app_state_resolve_agent(const char *id, bool confirm, uint32_t now_ms)
{
    if (id == NULL) { return; }
    lock();
    for (uint8_t i = 0; i < MAX_AGENTS; i++) {
        if (s_state.agents[i].used && strcmp(s_state.agents[i].id, id) == 0) {
            s_state.agents[i].state = confirm ? AGENT_RUNNING : AGENT_IDLE;
            str_copy(s_state.agents[i].msg, sizeof(s_state.agents[i].msg),
                     confirm ? "Approved - executing..." : "Denied by user");
            s_state.agents[i].since_ms = now_ms;
            s_state.agents[i].banner_dismissed = false;
            s_state.rev++;
            break;
        }
    }
    unlock();
}

void app_state_push_notify(const char *app, const char *title,
                           const char *body, uint32_t now_ms)
{
    lock();
    str_copy(s_state.latest_notify.app, sizeof(s_state.latest_notify.app), app);
    str_copy(s_state.latest_notify.title, sizeof(s_state.latest_notify.title), title);
    str_copy(s_state.latest_notify.body, sizeof(s_state.latest_notify.body), body);
    s_state.latest_notify.ts_ms = now_ms;
    s_state.notify_seq++;
    s_state.rev++;
    unlock();
}

void app_state_set_storage(bool is_usb, bool mounted, uint8_t count,
                           const storage_entry_t *files)
{
    if (count > MAX_STOR_FILES) { count = MAX_STOR_FILES; }
    lock();
    if (is_usb) {
        s_state.usb_mounted = mounted;
        s_state.usb_count   = mounted ? count : 0U;
        memset(s_state.usb_files, 0, sizeof(s_state.usb_files));
        if (mounted && files != NULL && count > 0U) {
            memcpy(s_state.usb_files, files, count * sizeof(storage_entry_t));
        }
    } else {
        s_state.sd_mounted = mounted;
        s_state.sd_count   = mounted ? count : 0U;
        memset(s_state.sd_files, 0, sizeof(s_state.sd_files));
        if (mounted && files != NULL && count > 0U) {
            memcpy(s_state.sd_files, files, count * sizeof(storage_entry_t));
        }
    }
    s_state.rev++;
    unlock();
}

void app_state_load_deck(const deck_btn_t deck[DECK_PAGES][DECK_BTNS_PAGE])
{
    if (deck == NULL) { return; }
    lock();
    memcpy(s_state.deck, deck, sizeof(s_state.deck));
    s_state.rev++;
    unlock();
}

void app_state_copy_deck(deck_btn_t out[DECK_PAGES][DECK_BTNS_PAGE])
{
    if (out == NULL) { return; }
    lock();
    memcpy(out, s_state.deck, sizeof(s_state.deck));
    unlock();
}
