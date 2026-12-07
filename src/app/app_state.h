#ifndef APP_STATE_H
#define APP_STATE_H

#include <stdint.h>
#include <stdbool.h>

#define DECK_PAGES      2U
#define DECK_BTNS_PAGE  8U
#define MAX_AGENTS      6U
#define MAX_NOTIFIES    4U
#define MAX_STOR_FILES  8U

typedef struct {
    char     name[16];
    uint32_t size_kb;
    bool     is_dir;
} storage_entry_t;

typedef enum {
    AGENT_IDLE = 0,
    AGENT_RUNNING,
    AGENT_WAIT_APPROVAL,
    AGENT_DONE,
    AGENT_ERROR
} agent_state_t;

typedef enum {
    AGENT_KIND_GENERIC = 0,
    AGENT_KIND_ANTIGRAVITY,
    AGENT_KIND_CLAUDE,
    AGENT_KIND_CODEX,
    AGENT_KIND_COPILOT,
    AGENT_KIND_CURSOR
} agent_kind_t;

typedef struct {
    uint8_t  cpu;
    uint8_t  ram;
    uint8_t  gpu;
    uint8_t  temp_c;
    uint8_t  disk_pct;
    uint16_t net_rx_mbps;
    uint16_t net_tx_mbps;
    uint16_t procs;
} sys_stats_t;

typedef struct {
    char     id[16];
    char     label[16];
    uint32_t color;
    bool     active_toggle;
} deck_btn_t;

typedef struct {
    bool          used;
    char          id[16];
    char          name[20];
    char          model[20];
    agent_kind_t  kind;
    agent_state_t state;
    char          msg[64];
    uint32_t      since_ms;
    bool          banner_dismissed;
} agent_info_t;

typedef struct {
    char     app[16];
    char     title[32];
    char     body[64];
    uint32_t ts_ms;
} notify_item_t;

typedef struct {
    bool          pc_connected;
    uint32_t      last_hb_ms;
    sys_stats_t   sys;
    uint8_t       volume;
    bool          muted;
    bool          mic_muted;
    bool          media_playing;
    uint8_t       vol_ch[4];
    bool          mute_ch[4];
    char          track_title[32];
    char          track_artist[24];
    uint8_t       track_pct;
    char          clock_hhmm[8];
    char          clock_date[16];
    uint8_t       brightness;
    uint8_t       enc_mode; /* 0 = Volume, 1 = Backlight */
    uint8_t       ui_style; /* 0 = Rounded, 1 = Flat, 2 = Minimal */
    uint8_t       dim_timeout_idx; /* 0 = Off, 1 = 60s, 2 = 180s, 3 = 300s */
    uint8_t       baud_idx; /* 0 = 115200, 1 = 230400 */
    uint8_t       start_mod; /* 0..5 startup module */
    uint8_t       start_page; /* 0..1 startup subpage */
    bool          led_enabled;
    uint8_t       led_test; /* 0=Auto, 1=Red, 2=Green, 3=Blue, 4=Off */
    bool          beep_master;
    bool          beep_touch;
    bool          beep_encoder;
    bool          beep_alert;
    deck_btn_t    deck[DECK_PAGES][DECK_BTNS_PAGE];
    agent_info_t  agents[MAX_AGENTS];
    notify_item_t latest_notify;
    uint32_t      notify_seq;
    bool          sd_mounted;
    bool          usb_mounted;
    uint8_t       sd_count;
    uint8_t       usb_count;
    storage_entry_t sd_files[MAX_STOR_FILES];
    storage_entry_t usb_files[MAX_STOR_FILES];
    uint32_t      rev;
} app_state_t;

void app_state_init(uint8_t initial_brightness);
void app_state_snapshot(app_state_t *out);
uint32_t app_state_get_rev(void);

void app_state_mark_pc_rx(uint32_t now_ms);
void app_state_check_pc_timeout(uint32_t now_ms, uint32_t timeout_ms);

void app_state_set_sys(uint8_t cpu, uint8_t ram, uint8_t gpu, uint8_t temp_c);
void app_state_set_sys_ext(uint8_t disk_pct, uint16_t net_rx_mbps, uint16_t net_tx_mbps, uint16_t procs);
void app_state_set_vol(uint8_t vol, bool muted, bool mic_muted, bool playing);
void app_state_set_mixer_ch(uint8_t ch, uint8_t vol, bool muted);
void app_state_set_track(const char *title, const char *artist, uint8_t pct);
void app_state_set_clock(const char *hhmm, const char *date_str);
void app_state_adjust_volume(int16_t delta);
void app_state_toggle_mute(void);
void app_state_toggle_mic(void);
void app_state_toggle_play(void);
void app_state_set_media_playing(bool playing);
void app_state_set_brightness(uint8_t pct);
void app_state_toggle_enc_mode(void);
void app_state_set_start_mod(uint8_t mod);
void app_state_set_start_page(uint8_t page);

void app_state_set_device_settings(bool led_en, uint8_t led_test,
                                   bool beep_master, bool beep_touch,
                                   bool beep_enc, bool beep_alert);
void app_state_set_appearance_and_power(uint8_t ui_style, uint8_t dim_idx, uint8_t baud_idx);

void app_state_set_deck_btn(uint8_t page, uint8_t idx, const char *id,
                            const char *label, uint32_t color, bool toggle);
void app_state_toggle_deck_btn(uint8_t page, uint8_t idx);
void app_state_load_deck(const deck_btn_t deck[DECK_PAGES][DECK_BTNS_PAGE]);
void app_state_copy_deck(deck_btn_t out[DECK_PAGES][DECK_BTNS_PAGE]);

void app_state_upsert_agent(const char *id, const char *name, agent_kind_t kind,
                            const char *model, agent_state_t state,
                            const char *msg, uint32_t now_ms);
void app_state_dismiss_agent_banner(const char *id);
void app_state_resolve_agent(const char *id, bool confirm, uint32_t now_ms);

void app_state_push_notify(const char *app, const char *title,
                           const char *body, uint32_t now_ms);

void app_state_set_storage(bool is_usb, bool mounted, uint8_t count,
                           const storage_entry_t *files);

#endif /* APP_STATE_H */
