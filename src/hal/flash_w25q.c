#include "flash_w25q.h"
#include "board_pins.h"
#include <string.h>

#define DEVICE_CFG_MAGIC   0x54465432UL /* "TFT2" */
#define DEVICE_CFG_VERSION 4U
#define DECK_CFG_MAGIC     0x4445434BUL /* "DECK" */
#define DECK_CFG_VERSION   1U

typedef struct {
    uint32_t   magic;
    uint16_t   version;
    uint16_t   reserved;
    uint32_t   src_crc32;
    deck_btn_t deck[DECK_PAGES][DECK_BTNS_PAGE];
    uint32_t   crc32;
} deck_flash_t;

static SPI_HandleTypeDef hspi3;
static uint32_t s_jedec_id = 0U;
static uint32_t s_cfg_sector_addr = 0x7FF000UL; /* Last 4KB of 8MB W25Q64 */
static bool s_present = false;

static inline void cs_low(void)  { HAL_GPIO_WritePin(W25Q_CS_PORT, W25Q_CS_PIN, GPIO_PIN_RESET); }
static inline void cs_high(void) { HAL_GPIO_WritePin(W25Q_CS_PORT, W25Q_CS_PIN, GPIO_PIN_SET); }

static uint8_t spi_xfer(uint8_t tx)
{
    uint8_t rx = 0xFFU;
    HAL_SPI_TransmitReceive(&hspi3, &tx, &rx, 1U, 50U);
    return rx;
}

static void write_enable(void)
{
    cs_low();
    spi_xfer(0x06U);
    cs_high();
}

static void wait_wip(void)
{
    for (uint32_t i = 0; i < 50000U; i++) {
        cs_low();
        spi_xfer(0x05U);
        uint8_t sr1 = spi_xfer(0xFFU);
        cs_high();
        if ((sr1 & 0x01U) == 0U) {
            break;
        }
    }
}

uint32_t flash_w25q_crc32_update(uint32_t crc_state, const uint8_t *data, uint32_t len)
{
    uint32_t crc = crc_state;
    for (uint32_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t b = 0; b < 8U; b++) {
            crc = (crc & 1U) ? ((crc >> 1) ^ 0xEDB88320UL) : (crc >> 1);
        }
    }
    return crc;
}

static uint32_t calc_crc32(const uint8_t *data, uint32_t len)
{
    return ~flash_w25q_crc32_update(0xFFFFFFFFUL, data, len);
}

bool flash_w25q_init(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_SPI3_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};

    /* PB6 = CS (software NSS) */
    gpio.Pin   = W25Q_CS_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(W25Q_CS_PORT, &gpio);
    cs_high();

    /* PB3 = SCK, PB4 = MISO, PB5 = MOSI (SPI3 AF6) */
    gpio.Pin       = GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5;
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_NOPULL;
    gpio.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF6_SPI3;
    HAL_GPIO_Init(GPIOB, &gpio);

    hspi3.Instance               = SPI3;
    hspi3.Init.Mode              = SPI_MODE_MASTER;
    hspi3.Init.Direction         = SPI_DIRECTION_2LINES;
    hspi3.Init.DataSize          = SPI_DATASIZE_8BIT;
    hspi3.Init.CLKPolarity       = SPI_POLARITY_LOW;
    hspi3.Init.CLKPhase          = SPI_PHASE_1EDGE;
    hspi3.Init.NSS               = SPI_NSS_SOFT;
    hspi3.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_4; /* 30MHz / 4 = 7.5MHz */
    hspi3.Init.FirstBit          = SPI_FIRSTBIT_MSB;
    hspi3.Init.TIMode            = SPI_TIMODE_DISABLE;
    hspi3.Init.CRCCalculation    = SPI_CRCCALCULATION_DISABLE;
    HAL_SPI_Init(&hspi3);

    cs_low();
    spi_xfer(0x9FU);
    uint8_t mfr = spi_xfer(0xFFU);
    uint8_t typ = spi_xfer(0xFFU);
    uint8_t cap = spi_xfer(0xFFU);
    cs_high();

    s_jedec_id = ((uint32_t)mfr << 16) | ((uint32_t)typ << 8) | cap;
    s_present  = (s_jedec_id != 0x000000UL && s_jedec_id != 0xFFFFFFUL);

    if (cap >= 0x14U && cap <= 0x18U) {
        uint32_t total_bytes = 1UL << cap; /* 0x16=4MB, 0x17=8MB */
        s_cfg_sector_addr = total_bytes - 4096UL;
    }

    return s_present;
}

bool flash_w25q_is_present(void)
{
    return s_present;
}

uint32_t flash_w25q_jedec_id(void)
{
    return s_jedec_id;
}

void flash_w25q_read(uint32_t addr, uint8_t *buf, uint32_t len)
{
    if (!s_present || buf == NULL || len == 0U) { return; }
    cs_low();
    spi_xfer(0x03U);
    spi_xfer((uint8_t)(addr >> 16));
    spi_xfer((uint8_t)(addr >> 8));
    spi_xfer((uint8_t)addr);
    for (uint32_t i = 0; i < len; i++) {
        buf[i] = spi_xfer(0xFFU);
    }
    cs_high();
}

bool flash_w25q_erase_sector_4k(uint32_t addr)
{
    if (!s_present) { return false; }
    write_enable();
    cs_low();
    spi_xfer(0x20U);
    spi_xfer((uint8_t)(addr >> 16));
    spi_xfer((uint8_t)(addr >> 8));
    spi_xfer((uint8_t)addr);
    cs_high();
    wait_wip();
    return true;
}

bool flash_w25q_write(uint32_t addr, const uint8_t *buf, uint32_t len)
{
    if (!s_present || buf == NULL || len == 0U) { return false; }

    uint32_t offset = 0U;
    while (offset < len) {
        uint32_t page_rem = 256U - ((addr + offset) & 0xFFU);
        uint32_t chunk = (len - offset < page_rem) ? (len - offset) : page_rem;

        write_enable();
        cs_low();
        spi_xfer(0x02U);
        spi_xfer((uint8_t)((addr + offset) >> 16));
        spi_xfer((uint8_t)((addr + offset) >> 8));
        spi_xfer((uint8_t)(addr + offset));
        for (uint32_t i = 0; i < chunk; i++) {
            spi_xfer(buf[offset + i]);
        }
        cs_high();
        wait_wip();
        offset += chunk;
    }
    return true;
}

bool device_cfg_load(device_cfg_t *cfg)
{
    if (cfg == NULL || !s_present) { return false; }
    device_cfg_t tmp;
    flash_w25q_read(s_cfg_sector_addr, (uint8_t *)&tmp, sizeof(tmp));
    if (tmp.magic != DEVICE_CFG_MAGIC || tmp.version != DEVICE_CFG_VERSION) {
        return false;
    }
    uint32_t expected = calc_crc32((const uint8_t *)&tmp, sizeof(tmp) - sizeof(uint32_t));
    if (tmp.crc32 != expected) {
        return false;
    }
    *cfg = tmp;
    return true;
}

bool device_cfg_save(const device_cfg_t *cfg)
{
    if (cfg == NULL || !s_present) { return false; }
    device_cfg_t tmp = *cfg;
    tmp.magic   = DEVICE_CFG_MAGIC;
    tmp.version = DEVICE_CFG_VERSION;
    tmp.crc32   = calc_crc32((const uint8_t *)&tmp, sizeof(tmp) - sizeof(uint32_t));

    if (!flash_w25q_erase_sector_4k(s_cfg_sector_addr)) {
        return false;
    }
    return flash_w25q_write(s_cfg_sector_addr, (const uint8_t *)&tmp, sizeof(tmp));
}

bool deck_cfg_load(deck_btn_t out[DECK_PAGES][DECK_BTNS_PAGE], uint32_t *out_src_crc)
{
    if (out == NULL || !s_present) { return false; }
    static deck_flash_t tmp;
    uint32_t addr = s_cfg_sector_addr - 4096UL;
    flash_w25q_read(addr, (uint8_t *)&tmp, sizeof(tmp));
    if (tmp.magic != DECK_CFG_MAGIC || tmp.version != DECK_CFG_VERSION) {
        return false;
    }
    uint32_t expected = calc_crc32((const uint8_t *)&tmp, sizeof(tmp) - sizeof(uint32_t));
    if (tmp.crc32 != expected) {
        return false;
    }
    memcpy(out, tmp.deck, sizeof(tmp.deck));
    if (out_src_crc != NULL) {
        *out_src_crc = tmp.src_crc32;
    }
    return true;
}

bool deck_cfg_save(const deck_btn_t deck[DECK_PAGES][DECK_BTNS_PAGE], uint32_t src_crc)
{
    if (deck == NULL || !s_present) { return false; }
    static deck_flash_t tmp;
    memset(&tmp, 0, sizeof(tmp));
    tmp.magic     = DECK_CFG_MAGIC;
    tmp.version   = DECK_CFG_VERSION;
    tmp.src_crc32 = src_crc;
    memcpy(tmp.deck, deck, sizeof(tmp.deck));
    tmp.crc32     = calc_crc32((const uint8_t *)&tmp, sizeof(tmp) - sizeof(uint32_t));

    uint32_t addr = s_cfg_sector_addr - 4096UL;
    if (!flash_w25q_erase_sector_4k(addr)) {
        return false;
    }
    return flash_w25q_write(addr, (const uint8_t *)&tmp, sizeof(tmp));
}
