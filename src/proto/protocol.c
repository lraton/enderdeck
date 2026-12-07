#include "protocol.h"
#include "app/app_state.h"
#include "hal/serial_link.h"
#include "hal/led_ws2812.h"
#include "hal/lcd_fsmc.h"
#include "hal/buzzer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static void (*s_proto_cfg_save_cb)(void) = NULL;
static void (*s_proto_cal_cb)(void) = NULL;

void protocol_set_cfg_save_cb(void (*cb)(void))
{
    s_proto_cfg_save_cb = cb;
}

void protocol_set_cal_cb(void (*cb)(void))
{
    s_proto_cal_cb = cb;
}

static const char *find_key(const char *json, const char *key)
{
    char pat[32];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char *p = strstr(json, pat);
    if (p == NULL) { return NULL; }
    p += strlen(pat);
    while (*p == ' ' || *p == '\t') { p++; }
    if (*p != ':') { return NULL; }
    p++;
    while (*p == ' ' || *p == '\t') { p++; }
    return p;
}

static bool json_get_str(const char *json, const char *key, char *out, size_t out_sz)
{
    const char *p = find_key(json, key);
    if (p == NULL || *p != '"') { return false; }
    p++;
    size_t i = 0U;
    while (*p != '\0' && *p != '"') {
        if (*p == '\\' && *(p + 1) != '\0') { p++; }
        if (i < (out_sz - 1U)) { out[i++] = *p; }
        p++;
    }
    out[i] = '\0';
    return true;
}

static bool json_get_int(const char *json, const char *key, int32_t *out)
{
    const char *p = find_key(json, key);
    if (p == NULL) { return false; }
    if (*p != '-' && !isdigit((unsigned char)*p)) { return false; }
    *out = (int32_t)strtol(p, NULL, 0);
    return true;
}

static bool json_get_bool(const char *json, const char *key, bool *out)
{
    const char *p = find_key(json, key);
    if (p == NULL) { return false; }
    if (*p == '1' || strncmp(p, "true", 4) == 0)  { *out = true;  return true; }
    if (*p == '0' || strncmp(p, "false", 5) == 0) { *out = false; return true; }
    return false;
}

static agent_state_t parse_agent_state(const char *st)
{
    if (strcmp(st, "run") == 0)  { return AGENT_RUNNING; }
    if (strcmp(st, "wait") == 0) { return AGENT_WAIT_APPROVAL; }
    if (strcmp(st, "done") == 0) { return AGENT_DONE; }
    if (strcmp(st, "err") == 0)  { return AGENT_ERROR; }
    return AGENT_IDLE;
}

static agent_kind_t parse_agent_kind(const char *k)
{
    if (strcmp(k, "antigravity") == 0) { return AGENT_KIND_ANTIGRAVITY; }
    if (strcmp(k, "claude") == 0)      { return AGENT_KIND_CLAUDE; }
    if (strcmp(k, "codex") == 0)       { return AGENT_KIND_CODEX; }
    if (strcmp(k, "copilot") == 0)     { return AGENT_KIND_COPILOT; }
    if (strcmp(k, "cursor") == 0)      { return AGENT_KIND_CURSOR; }
    return AGENT_KIND_GENERIC;
}

void protocol_process_line(const char *line, uint32_t now_ms)
{
    if (line == NULL || line[0] != '{') {
        return;
    }

    char type[20] = {0};
    if (!json_get_str(line, "t", type, sizeof(type))) {
        return;
    }

    app_state_mark_pc_rx(now_ms);

    if (strcmp(type, "hb") == 0) {
        return;
    }

    if (strcmp(type, "sys") == 0) {
        int32_t cpu = 0, ram = 0, gpu = 0, tmp = 0;
        int32_t disk = 71, rx = 0, tx = 0, procs = 0;
        (void)json_get_int(line, "cpu", &cpu);
        (void)json_get_int(line, "ram", &ram);
        (void)json_get_int(line, "gpu", &gpu);
        (void)json_get_int(line, "tmp", &tmp);
        app_state_set_sys((uint8_t)cpu, (uint8_t)ram, (uint8_t)gpu, (uint8_t)tmp);
        if (json_get_int(line, "disk", &disk) || json_get_int(line, "rx", &rx) ||
            json_get_int(line, "tx", &tx)     || json_get_int(line, "procs", &procs)) {
            app_state_set_sys_ext((uint8_t)disk, (uint16_t)rx, (uint16_t)tx, (uint16_t)procs);
        }
    } else if (strcmp(type, "time") == 0) {
        char hm[8] = {0}, dt[16] = {0};
        (void)json_get_str(line, "hm", hm, sizeof(hm));
        (void)json_get_str(line, "dt", dt, sizeof(dt));
        app_state_set_clock(hm, dt);
    } else if (strcmp(type, "track") == 0) {
        char title[32] = {0}, artist[24] = {0};
        int32_t pct = 0;
        bool play = false;
        (void)json_get_str(line, "title", title, sizeof(title));
        (void)json_get_str(line, "artist", artist, sizeof(artist));
        (void)json_get_int(line, "pct", &pct);
        app_state_set_track(title, artist, (uint8_t)pct);
        if (json_get_bool(line, "play", &play)) {
            app_state_set_media_playing(play);
        }
    } else if (strcmp(type, "vol") == 0) {
        int32_t v = 50;
        bool m = false, mic = false, play = true;
        (void)json_get_int(line, "v", &v);
        (void)json_get_bool(line, "m", &m);
        (void)json_get_bool(line, "mic", &mic);
        (void)json_get_bool(line, "play", &play);
        app_state_set_vol((uint8_t)v, m, mic, play);
    } else if (strcmp(type, "agent") == 0) {
        char id[16] = {0}, name[20] = {0}, kind[16] = {0}, model[20] = {0};
        char st[12] = {0}, msg[64] = {0};
        if (json_get_str(line, "id", id, sizeof(id))) {
            (void)json_get_str(line, "name", name, sizeof(name));
            (void)json_get_str(line, "kind", kind, sizeof(kind));
            (void)json_get_str(line, "model", model, sizeof(model));
            (void)json_get_str(line, "st", st, sizeof(st));
            (void)json_get_str(line, "msg", msg, sizeof(msg));
            app_state_upsert_agent(id, name, parse_agent_kind(kind), model,
                                   parse_agent_state(st), msg, now_ms);
        }
    } else if (strcmp(type, "notify") == 0) {
        char app[16] = {0}, title[32] = {0}, body[64] = {0};
        (void)json_get_str(line, "app", app, sizeof(app));
        (void)json_get_str(line, "title", title, sizeof(title));
        (void)json_get_str(line, "body", body, sizeof(body));
        app_state_push_notify(app, title, body, now_ms);
    } else if (strcmp(type, "btn_set") == 0) {
        int32_t page = 0, idx = 0, col = 0;
        bool on = false;
        char id[16] = {0}, lbl[16] = {0};
        (void)json_get_int(line, "p", &page);
        (void)json_get_int(line, "i", &idx);
        (void)json_get_str(line, "id", id, sizeof(id));
        (void)json_get_str(line, "lbl", lbl, sizeof(lbl));
        (void)json_get_int(line, "col", &col);
        (void)json_get_bool(line, "on", &on);
        app_state_set_deck_btn((uint8_t)page, (uint8_t)idx, id, lbl, (uint32_t)col, on);
    } else if (strcmp(type, "led") == 0) {
        int32_t m = 0;
        if (json_get_int(line, "m", &m) && m >= 0 && m < LED_MODE_COUNT) {
            led_set_mode((led_mode_t)m);
        }
    } else if (strcmp(type, "mix") == 0) {
        int32_t ch = 0, v = 50;
        bool m = false;
        if (json_get_int(line, "ch", &ch) && ch >= 0 && ch < 4) {
            (void)json_get_int(line, "v", &v);
            (void)json_get_bool(line, "m", &m);
            app_state_set_mixer_ch((uint8_t)ch, (uint8_t)v, m);
        }
    } else if (strcmp(type, "cfg_get") == 0) {
        protocol_send_cfg_sync();
    } else if (strcmp(type, "cfg_set") == 0) {
        static app_state_t st;
        app_state_snapshot(&st);
        int32_t bright = st.brightness;
        int32_t style  = st.ui_style;
        int32_t dim    = st.dim_timeout_idx;
        int32_t knob   = st.enc_mode;
        int32_t lmode  = (int32_t)led_get_mode();
        int32_t start_m = st.start_mod;
        int32_t start_p = st.start_page;
        bool led_en = st.led_enabled;
        bool bm = st.beep_master, bt = st.beep_touch, be = st.beep_encoder, ba = st.beep_alert;
        bool save = false;

        if (json_get_int(line, "bright", &bright)) {
            if (bright < 10)  { bright = 10; }
            if (bright > 100) { bright = 100; }
            app_state_set_brightness((uint8_t)bright);
            lcd_set_backlight((uint8_t)bright);
        }
        (void)json_get_bool(line, "led_en", &led_en);
        (void)json_get_bool(line, "beep_m", &bm);
        (void)json_get_bool(line, "beep_t", &bt);
        (void)json_get_bool(line, "beep_e", &be);
        (void)json_get_bool(line, "beep_a", &ba);
        app_state_set_device_settings(led_en, st.led_test, bm, bt, be, ba);
        led_set_enabled(led_en);
        buzzer_set_config(bm, bt, be, ba);

        if (json_get_int(line, "led_mode", &lmode) && lmode >= 0 && lmode < LED_MODE_COUNT) {
            led_set_mode((led_mode_t)lmode);
        }
        if (json_get_int(line, "style", &style) || json_get_int(line, "dim", &dim)) {
            app_state_set_appearance_and_power((uint8_t)style, (uint8_t)dim, st.baud_idx);
        }
        if (json_get_int(line, "knob", &knob) && ((uint8_t)(knob != 0) != st.enc_mode)) {
            app_state_toggle_enc_mode();
        }
        if (json_get_int(line, "start_mod", &start_m) && start_m >= 0 && start_m < 6) {
            app_state_set_start_mod((uint8_t)start_m);
        }
        if (json_get_int(line, "start_page", &start_p) && start_p >= 0 && start_p < 2) {
            app_state_set_start_page((uint8_t)start_p);
        }
        if (json_get_bool(line, "save", &save) && save && s_proto_cfg_save_cb != NULL) {
            s_proto_cfg_save_cb();
        }
        protocol_send_cfg_sync();
    } else if (strcmp(type, "cal") == 0) {
        if (s_proto_cal_cb != NULL) {
            s_proto_cal_cb();
        }
    }
}

void protocol_send_hello(void)
{
    serial_write_line("{\"t\":\"hello\",\"fw\":\"" ENDERDECK_FW_VERSION "\",\"hw\":\"TFT35_E3_V3.0\",\"name\":\"EnderDeck\"}");
}

void protocol_send_cfg_sync(void)
{
    static app_state_t st;
    app_state_snapshot(&st);
    char buf[180];
    snprintf(buf, sizeof(buf),
             "{\"t\":\"cfg_sync\",\"bright\":%u,\"led_en\":%u,\"led_mode\":%u,"
             "\"beep_m\":%u,\"beep_t\":%u,\"beep_e\":%u,\"beep_a\":%u,"
             "\"style\":%u,\"dim\":%u,\"knob\":%u,\"baud\":%u,\"start_mod\":%u,\"start_page\":%u}",
             (unsigned)st.brightness, st.led_enabled ? 1U : 0U, (unsigned)led_get_mode(),
             st.beep_master ? 1U : 0U, st.beep_touch ? 1U : 0U,
             st.beep_encoder ? 1U : 0U, st.beep_alert ? 1U : 0U,
             (unsigned)st.ui_style, (unsigned)st.dim_timeout_idx,
             (unsigned)st.enc_mode, (unsigned)st.baud_idx,
             (unsigned)st.start_mod, (unsigned)st.start_page);
    serial_write_line(buf);
}

void protocol_send_btn(const char *id, const char *ev)
{
    char buf[96];
    snprintf(buf, sizeof(buf), "{\"t\":\"btn\",\"id\":\"%s\",\"ev\":\"%s\"}",
             id ? id : "", ev ? ev : "click");
    serial_write_line(buf);
}

void protocol_send_agent_resp(const char *id, bool confirm)
{
    char buf[96];
    snprintf(buf, sizeof(buf), "{\"t\":\"agent_resp\",\"id\":\"%s\",\"act\":\"%s\"}",
             id ? id : "", confirm ? "confirm" : "deny");
    serial_write_line(buf);
}

void protocol_send_vol(uint8_t vol, bool muted, bool mic_muted)
{
    char buf[96];
    snprintf(buf, sizeof(buf), "{\"t\":\"vol_set\",\"v\":%u,\"m\":%u,\"mic\":%u}",
             (unsigned)vol, muted ? 1U : 0U, mic_muted ? 1U : 0U);
    serial_write_line(buf);
}

void protocol_send_mix(uint8_t ch, uint8_t vol, bool muted)
{
    char buf[80];
    snprintf(buf, sizeof(buf), "{\"t\":\"mix_set\",\"ch\":%u,\"v\":%u,\"m\":%u}",
             (unsigned)ch, (unsigned)vol, muted ? 1U : 0U);
    serial_write_line(buf);
}

void protocol_send_media(const char *cmd)
{
    char buf[64];
    snprintf(buf, sizeof(buf), "{\"t\":\"media\",\"cmd\":\"%s\"}", cmd ? cmd : "play");
    serial_write_line(buf);
}
