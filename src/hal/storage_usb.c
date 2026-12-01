#include "storage_usb.h"
#include "usbh_core.h"
#include "usbh_msc.h"
#include "stm32f2xx_hal.h"

extern HCD_HandleTypeDef hhcd_USB_OTG_FS;

static USBH_HandleTypeDef hUsbHostFS;
static volatile bool s_usb_ready = false;

static void usbh_user_process(USBH_HandleTypeDef *phost, uint8_t id)
{
    (void)phost;
    if (id == HOST_USER_CLASS_ACTIVE) {
        s_usb_ready = true;
    } else if (id == HOST_USER_DISCONNECTION) {
        s_usb_ready = false;
    }
}

void storage_usb_init(void)
{
    s_usb_ready = false;
    (void)USBH_Init(&hUsbHostFS, usbh_user_process, 0U);
    (void)USBH_RegisterClass(&hUsbHostFS, USBH_MSC_CLASS);
    (void)USBH_Start(&hUsbHostFS);
}

void storage_usb_process(void)
{
    (void)USBH_Process(&hUsbHostFS);
}

bool storage_usb_is_ready(void)
{
    return s_usb_ready && (USBH_MSC_IsReady(&hUsbHostFS) != 0U);
}

void storage_usb_irq_handler(void)
{
    HAL_HCD_IRQHandler(&hhcd_USB_OTG_FS);
}

static DSTATUS usbh_disk_initialize(BYTE lun)
{
    (void)lun;
    return storage_usb_is_ready() ? 0U : STA_NOINIT;
}

static DSTATUS usbh_disk_status(BYTE lun)
{
    return (USBH_MSC_UnitIsReady(&hUsbHostFS, lun) != 0U) ? 0U : STA_NOINIT;
}

static DRESULT usbh_disk_read(BYTE lun, BYTE *buff, DWORD sector, UINT count)
{
    if (!storage_usb_is_ready()) { return RES_NOTRDY; }
    USBH_StatusTypeDef st = USBH_MSC_Read(&hUsbHostFS, lun, sector, buff, count);
    return (st == USBH_OK) ? RES_OK : RES_ERROR;
}

const Diskio_drvTypeDef USBH_MSC_Driver = {
    usbh_disk_initialize,
    usbh_disk_status,
    usbh_disk_read,
#if _USE_WRITE == 1
    NULL,
#endif
#if _USE_IOCTL == 1
    NULL,
#endif
};
