#ifndef STORAGE_USB_H
#define STORAGE_USB_H

#include <stdbool.h>
#include "ff_gen_drv.h"

void storage_usb_init(void);
void storage_usb_process(void);
bool storage_usb_is_ready(void);
void storage_usb_irq_handler(void);

extern const Diskio_drvTypeDef USBH_MSC_Driver;

#endif /* STORAGE_USB_H */
