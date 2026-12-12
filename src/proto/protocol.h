#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdbool.h>
#include <stdint.h>

#define ENDERDECK_FW_VERSION "1.0.0-beta.1"

void protocol_set_cfg_save_cb(void (*cb)(void));
void protocol_set_cal_cb(void (*cb)(void));
void protocol_process_line(const char *line, uint32_t now_ms);

void protocol_send_hello(void);
void protocol_send_cfg_sync(void);
void protocol_send_btn(const char *id, const char *ev);
void protocol_send_agent_resp(const char *id, bool confirm);
void protocol_send_vol(uint8_t vol, bool muted, bool mic_muted);
void protocol_send_mix(uint8_t ch, uint8_t vol, bool muted);
void protocol_send_media(const char *cmd);

#endif /* PROTOCOL_H */
