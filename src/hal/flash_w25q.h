#ifndef FLASH_W25Q_H
#define FLASH_W25Q_H

#include <stdint.h>
#include <stdbool.h>
#include "touch_xpt2046.h"
#include "led_ws2812.h"
#include "app/app_state.h"

typedef struct {
    uint32_t magic;
    uint16_t version;
    uint8_t  brightness;
    uint8_t  led_mode;
    uint8_t  led_enabled;
    uint8_t  beep_master;
    uint8_t  beep_touch;
    uint8_t  beep_encoder;
    uint8_t  beep_alert;
    uint8_t  ui_style;        /* 0=Rounded, 1=Flat, 2=Minimal */
    uint8_t  dim_timeout_idx; /* 0=Off, 1=60s, 2=180s, 3=300s */
    uint8_t  baud_idx;        /* 0=115200, 1=230400 */
    uint8_t  enc_mode;        /* 0=Volume, 1=Backlight */
    uint8_t  start_mod;       /* 0..5 startup module */
    uint8_t  start_page;      /* 0..1 startup subpage */
    uint8_t  reserved[1];
    uint32_t fw_build_id;
    touch_cal_t touch_cal;
    uint32_t crc32;
} device_cfg_t;

bool     flash_w25q_init(void);
bool     flash_w25q_is_present(void);
uint32_t flash_w25q_jedec_id(void);
void     flash_w25q_read(uint32_t addr, uint8_t *buf, uint32_t len);
bool     flash_w25q_erase_sector_4k(uint32_t addr);
bool     flash_w25q_write(uint32_t addr, const uint8_t *buf, uint32_t len);

bool device_cfg_load(device_cfg_t *cfg);
bool device_cfg_save(const device_cfg_t *cfg);

bool deck_cfg_load(deck_btn_t out[DECK_PAGES][DECK_BTNS_PAGE], uint32_t *out_src_crc);
bool deck_cfg_save(const deck_btn_t deck[DECK_PAGES][DECK_BTNS_PAGE], uint32_t src_crc);
uint32_t flash_w25q_crc32_update(uint32_t crc_state, const uint8_t *data, uint32_t len);

#endif /* FLASH_W25Q_H */
