#include "protocol.h"
#include "app/app_state.h"
#include "hal/serial_link.h"
#include "hal/led_ws2812.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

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
        (void)json_get_str(line, "title", title, sizeof(title));
        (void)json_get_str(line, "artist", artist, sizeof(artist));
        (void)json_get_int(line, "pct", &pct);
        app_state_set_track(title, artist, (uint8_t)pct);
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
    }
}

void protocol_send_hello(void)
{
    serial_write_line("{\"t\":\"hello\",\"fw\":\"0.6.0\",\"hw\":\"TFT35_E3_V3.0\",\"name\":\"EnderDeck\"}");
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

void protocol_send_media(const char *cmd)
{
    char buf[64];
    snprintf(buf, sizeof(buf), "{\"t\":\"media\",\"cmd\":\"%s\"}", cmd ? cmd : "play");
    serial_write_line(buf);
}
