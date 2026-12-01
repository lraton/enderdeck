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
    s_state.volume          = 72U;
    s_state.muted           = false;
    s_state.mic_muted       = false;
    s_state.media_playing   = true;
    s_state.brightness      = initial_brightness;
    s_state.enc_mode        = 0U;
    s_state.ui_style        = 0U;
    s_state.dim_timeout_idx = 0U;
    s_state.baud_idx        = 0U;
    s_state.led_enabled     = true;
    s_state.led_test      = 0U;
    s_state.beep_master   = true;
    s_state.beep_touch    = true;
    s_state.beep_encoder  = true;
    s_state.beep_alert    = true;

    static const deck_btn_t def_p0[DECK_BTNS_PAGE] = {
        { "vscode",     "VS Code",    0x00E5FF, false },
        { "terminal",   "Terminal",   0x10B981, false },
        { "browser",    "Browser",    0x3B82F6, false },
        { "spotify",    "Spotify",    0x22C55E, false },
        { "mic_mute",   "Mic Mute",   0xF43F5E, false },
        { "discord",    "Discord",    0x8B5CF6, false },
        { "screenshot", "Snip",       0xF59E0B, false },
        { "lock_pc",    "Lock PC",    0x64748B, false }
    };
    static const deck_btn_t def_p1[DECK_BTNS_PAGE] = {
        { "git_sync",   "Git Sync",   0xF59E0B, false },
        { "docker",     "Docker",     0x00E5FF, false },
        { "build",      "Build",      0x10B981, false },
        { "tests",      "Run Tests",  0x8B5CF6, false },
        { "obs_rec",    "OBS Rec",    0xF43F5E, false },
        { "notes",      "Notes",      0x3B82F6, false },
        { "calc",       "Calc",       0x64748B, false },
        { "sleep",      "Sleep",      0x475569, false }
    };

    memcpy(s_state.deck[0], def_p0, sizeof(def_p0));
    memcpy(s_state.deck[1], def_p1, sizeof(def_p1));

    str_copy(s_state.latest_notify.app, sizeof(s_state.latest_notify.app), "TFT35Deck");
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

void app_state_set_vol(uint8_t vol, bool muted, bool mic_muted, bool playing)
{
    lock();
    s_state.volume        = (vol > 100U) ? 100U : vol;
    s_state.muted         = muted;
    s_state.mic_muted     = mic_muted;
    s_state.media_playing = playing;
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
    if (v > 0 && s_state.muted) {
        s_state.muted = false;
    }
    s_state.rev++;
    unlock();
}

void app_state_toggle_mute(void)
{
    lock();
    s_state.muted = !s_state.muted;
    s_state.rev++;
    unlock();
}

void app_state_toggle_mic(void)
{
    lock();
    s_state.mic_muted = !s_state.mic_muted;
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
