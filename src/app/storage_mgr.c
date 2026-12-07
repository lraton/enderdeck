#include "storage_mgr.h"
#include "app_state.h"
#include "hal/storage_sd.h"
#include "hal/storage_usb.h"
#include "hal/flash_w25q.h"
#include "hal/buzzer.h"
#include "proto/protocol.h"
#include "ff.h"
#include "ff_gen_drv.h"
#include <string.h>

static char  s_sd_path[4];
static char  s_usb_path[4];
static FATFS s_sd_fs;
static FATFS s_usb_fs;

static bool  s_sd_mounted = false;
static bool  s_usb_mounted = false;
static volatile bool s_refresh_req = false;

static void load_deck_txt(const char *path, uint32_t now_ms)
{
    FIL fp;
    if (f_open(&fp, path, FA_READ) != FR_OK) {
        return;
    }

    /* Pass 1: compute CRC32 of DECK.TXT to avoid re-installing on every boot */
    uint32_t crc_state = 0xFFFFFFFFUL;
    uint32_t total_bytes = 0U;
    uint8_t chunk[128];
    UINT br = 0U;
    while (f_read(&fp, chunk, sizeof(chunk), &br) == FR_OK && br > 0U) {
        crc_state = flash_w25q_crc32_update(crc_state, chunk, br);
        total_bytes += br;
    }
    (void)f_close(&fp);

    if (total_bytes == 0U) {
        return;
    }
    uint32_t file_crc = ~crc_state;
    if (file_crc == 0U) {
        file_crc = 1U;
    }

    static deck_btn_t s_tmp_deck[DECK_PAGES][DECK_BTNS_PAGE];
    uint32_t saved_src_crc = 0U;
    if (deck_cfg_load(s_tmp_deck, &saved_src_crc) && saved_src_crc == file_crc) {
        return;
    }

    /* Pass 2: apply lines and persist to onboard W25Q64 Flash */
    if (f_open(&fp, path, FA_READ) != FR_OK) {
        return;
    }

    char line[192];
    uint16_t applied = 0U;
    while (f_gets(line, sizeof(line), &fp) != NULL) {
        size_t len = strlen(line);
        while (len > 0U && (line[len - 1U] == '\r' || line[len - 1U] == '\n')) {
            line[--len] = '\0';
        }
        if (len > 2U && line[0] == '{') {
            protocol_process_line(line, now_ms);
            applied++;
        }
    }
    (void)f_close(&fp);

    if (applied > 0U) {
        app_state_copy_deck(s_tmp_deck);
        if (deck_cfg_save(s_tmp_deck, file_crc)) {
            buzzer_play(BUZZ_CONFIRM);
            app_state_push_notify("DECK", "Installed to Flash", "You can safely remove SD/USB", now_ms);
        }
    }
}

static uint8_t scan_root_dir(const char *drive, storage_entry_t *out)
{
    DIR dir;
    FILINFO fno;
    uint8_t cnt = 0U;

    if (f_opendir(&dir, drive) != FR_OK) {
        return 0U;
    }

    while (cnt < MAX_STOR_FILES) {
        if (f_readdir(&dir, &fno) != FR_OK || fno.fname[0] == '\0') {
            break;
        }
        if (fno.fname[0] == '.') {
            continue;
        }
        strncpy(out[cnt].name, fno.fname, sizeof(out[cnt].name) - 1U);
        out[cnt].name[sizeof(out[cnt].name) - 1U] = '\0';
        out[cnt].is_dir  = ((fno.fattrib & AM_DIR) != 0U);
        out[cnt].size_kb = (fno.fsize > 0UL && fno.fsize < 1024UL) ? 1UL : (fno.fsize / 1024UL);
        cnt++;
    }
    (void)f_closedir(&dir);
    return cnt;
}

static void mount_and_scan(bool is_usb, uint32_t now_ms)
{
    const char *path = is_usb ? s_usb_path : s_sd_path;
    FATFS *fs = is_usb ? &s_usb_fs : &s_sd_fs;
    storage_entry_t entries[MAX_STOR_FILES];
    memset(entries, 0, sizeof(entries));

    if (f_mount(fs, path, 1U) == FR_OK) {
        uint8_t cnt = scan_root_dir(path, entries);
        app_state_set_storage(is_usb, true, cnt, entries);
        load_deck_txt(is_usb ? "1:/DECK.TXT" : "0:/DECK.TXT", now_ms);
        if (is_usb) { s_usb_mounted = true; }
        else        { s_sd_mounted = true; }
    } else {
        app_state_set_storage(is_usb, false, 0U, NULL);
    }
}

void storage_mgr_init(void)
{
    storage_sd_gpio_init();
    (void)FATFS_LinkDriver(&SD_SPI_Driver, s_sd_path);
    (void)FATFS_LinkDriver(&USBH_MSC_Driver, s_usb_path);
    storage_usb_init();
}

void storage_mgr_request_refresh(void)
{
    s_refresh_req = true;
}

void storage_mgr_poll(uint32_t now_ms)
{
    storage_usb_process();

    bool sd_ins = storage_sd_is_inserted();
    if (sd_ins && (!s_sd_mounted || s_refresh_req)) {
        mount_and_scan(false, now_ms);
    } else if (!sd_ins && s_sd_mounted) {
        (void)f_mount(NULL, s_sd_path, 0U);
        s_sd_mounted = false;
        app_state_set_storage(false, false, 0U, NULL);
    }

    bool usb_rdy = storage_usb_is_ready();
    if (usb_rdy && (!s_usb_mounted || s_refresh_req)) {
        mount_and_scan(true, now_ms);
    } else if (!usb_rdy && s_usb_mounted) {
        (void)f_mount(NULL, s_usb_path, 0U);
        s_usb_mounted = false;
        app_state_set_storage(true, false, 0U, NULL);
    }

    s_refresh_req = false;
}
