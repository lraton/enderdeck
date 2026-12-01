#include "storage_mgr.h"
#include "app_state.h"
#include "hal/storage_sd.h"
#include "hal/storage_usb.h"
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

    char line[192];
    while (f_gets(line, sizeof(line), &fp) != NULL) {
        size_t len = strlen(line);
        while (len > 0U && (line[len - 1U] == '\r' || line[len - 1U] == '\n')) {
            line[--len] = '\0';
        }
        if (len > 2U && line[0] == '{') {
            protocol_process_line(line, now_ms);
        }
    }
    (void)f_close(&fp);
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
