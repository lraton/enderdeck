#include "storage_sd.h"
#include "board_pins.h"

static SPI_HandleTypeDef hspi1;
static DSTATUS s_sd_stat = STA_NOINIT;
static bool    s_sdhc = false;

static inline void sd_cs_low(void)  { HAL_GPIO_WritePin(SD_CS_PORT, SD_CS_PIN, GPIO_PIN_RESET); }
static inline void sd_cs_high(void) { HAL_GPIO_WritePin(SD_CS_PORT, SD_CS_PIN, GPIO_PIN_SET); }

static uint8_t sd_spi_xfer(uint8_t tx)
{
    uint8_t rx = 0xFFU;
    (void)HAL_SPI_TransmitReceive(&hspi1, &tx, &rx, 1U, 20U);
    return rx;
}

static void sd_set_speed(uint32_t prescaler)
{
    __HAL_SPI_DISABLE(&hspi1);
    hspi1.Instance->CR1 = (hspi1.Instance->CR1 & ~SPI_CR1_BR_Msk) | prescaler;
    __HAL_SPI_ENABLE(&hspi1);
}

static bool sd_wait_ready(uint32_t timeout_ms)
{
    uint32_t start = HAL_GetTick();
    do {
        if (sd_spi_xfer(0xFFU) == 0xFFU) {
            return true;
        }
    } while ((HAL_GetTick() - start) < timeout_ms);
    return false;
}

static uint8_t sd_send_cmd(uint8_t cmd, uint32_t arg)
{
    if (cmd & 0x80U) {
        cmd &= 0x7FU;
        uint8_t res = sd_send_cmd(55U, 0U);
        if (res > 1U) { return res; }
    }

    sd_cs_high();
    (void)sd_spi_xfer(0xFFU);
    sd_cs_low();
    if (!sd_wait_ready(50U)) {
        sd_cs_high();
        return 0xFFU;
    }

    sd_spi_xfer((uint8_t)(0x40U | cmd));
    sd_spi_xfer((uint8_t)(arg >> 24));
    sd_spi_xfer((uint8_t)(arg >> 16));
    sd_spi_xfer((uint8_t)(arg >> 8));
    sd_spi_xfer((uint8_t)arg);

    uint8_t crc = 0x01U;
    if (cmd == 0U) { crc = 0x95U; }
    if (cmd == 8U) { crc = 0x87U; }
    sd_spi_xfer(crc);

    uint8_t n = 10U;
    uint8_t res = 0xFFU;
    do {
        res = sd_spi_xfer(0xFFU);
    } while ((res & 0x80U) && --n);

    return res;
}

static bool sd_recv_datablock(uint8_t *buff, uint32_t btr)
{
    uint8_t token = 0xFFU;
    uint32_t start = HAL_GetTick();
    do {
        token = sd_spi_xfer(0xFFU);
    } while ((token == 0xFFU) && ((HAL_GetTick() - start) < 150U));

    if (token != 0xFEU) {
        return false;
    }

    for (uint32_t i = 0; i < btr; i++) {
        buff[i] = sd_spi_xfer(0xFFU);
    }
    (void)sd_spi_xfer(0xFFU);
    (void)sd_spi_xfer(0xFFU);
    return true;
}

void storage_sd_gpio_init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_SPI1_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};

    /* SD_CD (PC4) active-low */
    gpio.Pin  = SD_CD_PIN;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(SD_CD_PORT, &gpio);

    /* SD_CS (PA4) */
    gpio.Pin   = SD_CS_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(SD_CS_PORT, &gpio);
    sd_cs_high();

    /* SPI1: PA5 SCK, PA6 MISO, PA7 MOSI */
    gpio.Pin       = SD_SCK_PIN | SD_MISO_PIN | SD_MOSI_PIN;
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_PULLUP;
    gpio.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF5_SPI1;
    HAL_GPIO_Init(GPIOA, &gpio);

    hspi1.Instance               = SPI1;
    hspi1.Init.Mode              = SPI_MODE_MASTER;
    hspi1.Init.Direction         = SPI_DIRECTION_2LINES;
    hspi1.Init.DataSize          = SPI_DATASIZE_8BIT;
    hspi1.Init.CLKPolarity       = SPI_POLARITY_LOW;
    hspi1.Init.CLKPhase          = SPI_PHASE_1EDGE;
    hspi1.Init.NSS               = SPI_NSS_SOFT;
    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_128; /* ~468 kHz init */
    hspi1.Init.FirstBit          = SPI_FIRSTBIT_MSB;
    hspi1.Init.TIMode            = SPI_TIMODE_DISABLE;
    hspi1.Init.CRCCalculation    = SPI_CRCCALCULATION_DISABLE;
    HAL_SPI_Init(&hspi1);
}

bool storage_sd_is_inserted(void)
{
    return (HAL_GPIO_ReadPin(SD_CD_PORT, SD_CD_PIN) == GPIO_PIN_RESET);
}

static DSTATUS sd_disk_initialize(BYTE lun)
{
    (void)lun;
    if (!storage_sd_is_inserted()) {
        s_sd_stat = STA_NOINIT | STA_NODISK;
        return s_sd_stat;
    }

    sd_set_speed(SPI_BAUDRATEPRESCALER_128);
    sd_cs_high();
    for (uint8_t i = 0; i < 10U; i++) {
        (void)sd_spi_xfer(0xFFU);
    }

    s_sdhc = false;
    bool ok = false;

    if (sd_send_cmd(0U, 0UL) == 1U) {
        uint32_t start = HAL_GetTick();
        if (sd_send_cmd(8U, 0x1AAUL) == 1U) {
            uint8_t ocr[4];
            for (uint8_t i = 0; i < 4U; i++) { ocr[i] = sd_spi_xfer(0xFFU); }
            if (ocr[2] == 0x01U && ocr[3] == 0xAAU) {
                while ((HAL_GetTick() - start) < 1000U) {
                    if (sd_send_cmd(0x80U | 41U, 1UL << 30) == 0U) {
                        break;
                    }
                }
                if ((HAL_GetTick() - start) < 1000U && sd_send_cmd(58U, 0UL) == 0U) {
                    for (uint8_t i = 0; i < 4U; i++) { ocr[i] = sd_spi_xfer(0xFFU); }
                    s_sdhc = ((ocr[0] & 0x40U) != 0U);
                    ok = true;
                }
            }
        } else {
            uint8_t cmd = (sd_send_cmd(0x80U | 41U, 0UL) <= 1U) ? (0x80U | 41U) : 1U;
            while ((HAL_GetTick() - start) < 1000U) {
                if (sd_send_cmd(cmd, 0UL) == 0U) {
                    ok = true;
                    break;
                }
            }
            if (ok && sd_send_cmd(16U, 512UL) != 0U) {
                ok = false;
            }
        }
    }

    sd_cs_high();
    (void)sd_spi_xfer(0xFFU);

    if (ok) {
        sd_set_speed(SPI_BAUDRATEPRESCALER_8); /* 60 MHz / 8 = 7.5 MHz */
        s_sd_stat = 0U;
    } else {
        s_sd_stat = STA_NOINIT;
    }
    return s_sd_stat;
}

static DSTATUS sd_disk_status(BYTE lun)
{
    (void)lun;
    if (!storage_sd_is_inserted()) {
        s_sd_stat = STA_NOINIT | STA_NODISK;
    }
    return s_sd_stat;
}

static DRESULT sd_disk_read(BYTE lun, BYTE *buff, DWORD sector, UINT count)
{
    (void)lun;
    if (s_sd_stat & STA_NOINIT) { return RES_NOTRDY; }
    if (!s_sdhc) { sector *= 512UL; }

    if (count == 1U) {
        if (sd_send_cmd(17U, sector) == 0U && sd_recv_datablock(buff, 512U)) {
            count = 0U;
        }
    } else {
        if (sd_send_cmd(18U, sector) == 0U) {
            do {
                if (!sd_recv_datablock(buff, 512U)) { break; }
                buff += 512U;
            } while (--count);
            (void)sd_send_cmd(12U, 0UL);
        }
    }

    sd_cs_high();
    (void)sd_spi_xfer(0xFFU);
    return (count == 0U) ? RES_OK : RES_ERROR;
}

const Diskio_drvTypeDef SD_SPI_Driver = {
    sd_disk_initialize,
    sd_disk_status,
    sd_disk_read,
#if _USE_WRITE == 1
    NULL,
#endif
#if _USE_IOCTL == 1
    NULL,
#endif
};
