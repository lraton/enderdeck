#ifndef STORAGE_SD_H
#define STORAGE_SD_H

#include <stdbool.h>
#include "ff_gen_drv.h"

void storage_sd_gpio_init(void);
bool storage_sd_is_inserted(void);

extern const Diskio_drvTypeDef SD_SPI_Driver;

#endif /* STORAGE_SD_H */
