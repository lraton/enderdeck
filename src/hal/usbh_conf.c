#include "usbh_core.h"
#include "board_pins.h"
#include "FreeRTOS.h"
#include "task.h"

HCD_HandleTypeDef hhcd_USB_OTG_FS;

void HAL_HCD_MspInit(HCD_HandleTypeDef *hhcd)
{
    if (hhcd->Instance == USB_OTG_FS) {
        __HAL_RCC_GPIOA_CLK_ENABLE();
        __HAL_RCC_USB_OTG_FS_CLK_ENABLE();

        GPIO_InitTypeDef gpio = {0};
        gpio.Pin       = USB_DM_PIN | USB_DP_PIN;
        gpio.Mode      = GPIO_MODE_AF_PP;
        gpio.Pull      = GPIO_NOPULL;
        gpio.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
        gpio.Alternate = GPIO_AF10_OTG_FS;
        HAL_GPIO_Init(GPIOA, &gpio);

        HAL_NVIC_SetPriority(OTG_FS_IRQn, 6U, 0U);
        HAL_NVIC_EnableIRQ(OTG_FS_IRQn);
    }
}

void HAL_HCD_MspDeInit(HCD_HandleTypeDef *hhcd)
{
    if (hhcd->Instance == USB_OTG_FS) {
        __HAL_RCC_USB_OTG_FS_CLK_DISABLE();
        HAL_NVIC_DisableIRQ(OTG_FS_IRQn);
    }
}

void HAL_HCD_SOF_Callback(HCD_HandleTypeDef *hhcd)         { USBH_LL_IncTimer(hhcd->pData); }
void HAL_HCD_Connect_Callback(HCD_HandleTypeDef *hhcd)     { USBH_LL_Connect(hhcd->pData); }
void HAL_HCD_Disconnect_Callback(HCD_HandleTypeDef *hhcd)  { USBH_LL_Disconnect(hhcd->pData); }
void HAL_HCD_PortEnabled_Callback(HCD_HandleTypeDef *hhcd) { USBH_LL_PortEnabled(hhcd->pData); }
void HAL_HCD_PortDisabled_Callback(HCD_HandleTypeDef *hhcd){ USBH_LL_PortDisabled(hhcd->pData); }

void HAL_HCD_HC_NotifyURBChange_Callback(HCD_HandleTypeDef *hhcd, uint8_t chnum, HCD_URBStateTypeDef urb_state)
{
    (void)hhcd;
    (void)chnum;
    (void)urb_state;
}

USBH_StatusTypeDef USBH_LL_Init(USBH_HandleTypeDef *phost)
{
    hhcd_USB_OTG_FS.pData = phost;
    phost->pData = &hhcd_USB_OTG_FS;

    hhcd_USB_OTG_FS.Instance                 = USB_OTG_FS;
    hhcd_USB_OTG_FS.Init.Host_channels       = 8U;
    hhcd_USB_OTG_FS.Init.speed               = HCD_SPEED_FULL;
    hhcd_USB_OTG_FS.Init.dma_enable          = DISABLE;
    hhcd_USB_OTG_FS.Init.phy_itface          = HCD_PHY_EMBEDDED;
    hhcd_USB_OTG_FS.Init.Sof_enable          = DISABLE;
    hhcd_USB_OTG_FS.Init.vbus_sensing_enable = DISABLE;

    if (HAL_HCD_Init(&hhcd_USB_OTG_FS) != HAL_OK) {
        return USBH_FAIL;
    }
    USBH_LL_SetTimer(phost, HAL_HCD_GetCurrentFrame(&hhcd_USB_OTG_FS));
    return USBH_OK;
}

USBH_StatusTypeDef USBH_LL_DeInit(USBH_HandleTypeDef *phost)
{
    (void)HAL_HCD_DeInit(phost->pData);
    return USBH_OK;
}

USBH_StatusTypeDef USBH_LL_Start(USBH_HandleTypeDef *phost)
{
    (void)HAL_HCD_Start(phost->pData);
    return USBH_OK;
}

USBH_StatusTypeDef USBH_LL_Stop(USBH_HandleTypeDef *phost)
{
    (void)HAL_HCD_Stop(phost->pData);
    return USBH_OK;
}

USBH_SpeedTypeDef USBH_LL_GetSpeed(USBH_HandleTypeDef *phost)
{
    uint32_t s = HAL_HCD_GetCurrentSpeed(phost->pData);
    return (s == 2U) ? USBH_SPEED_LOW : USBH_SPEED_FULL;
}

USBH_StatusTypeDef USBH_LL_ResetPort(USBH_HandleTypeDef *phost)
{
    (void)HAL_HCD_ResetPort(phost->pData);
    return USBH_OK;
}

uint32_t USBH_LL_GetLastXferSize(USBH_HandleTypeDef *phost, uint8_t pipe)
{
    return HAL_HCD_HC_GetXferCount(phost->pData, pipe);
}

USBH_StatusTypeDef USBH_LL_OpenPipe(USBH_HandleTypeDef *phost, uint8_t pipe_num,
                                    uint8_t epnum, uint8_t dev_address,
                                    uint8_t speed, uint8_t ep_type, uint16_t mps)
{
    (void)HAL_HCD_HC_Init(phost->pData, pipe_num, epnum, dev_address, speed, ep_type, mps);
    return USBH_OK;
}

USBH_StatusTypeDef USBH_LL_ClosePipe(USBH_HandleTypeDef *phost, uint8_t pipe)
{
    (void)HAL_HCD_HC_Halt(phost->pData, pipe);
    return USBH_OK;
}

USBH_StatusTypeDef USBH_LL_SubmitURB(USBH_HandleTypeDef *phost, uint8_t pipe,
                                     uint8_t direction, uint8_t ep_type, uint8_t token,
                                     uint8_t *pbuff, uint16_t length, uint8_t do_ping)
{
    (void)HAL_HCD_HC_SubmitRequest(phost->pData, pipe, direction, ep_type,
                                   token, pbuff, length, do_ping);
    return USBH_OK;
}

USBH_URBStateTypeDef USBH_LL_GetURBState(USBH_HandleTypeDef *phost, uint8_t pipe)
{
    return (USBH_URBStateTypeDef)HAL_HCD_HC_GetURBState(phost->pData, pipe);
}

USBH_StatusTypeDef USBH_LL_DriverVBUS(USBH_HandleTypeDef *phost, uint8_t state)
{
    (void)phost;
    (void)state;
    return USBH_OK;
}

USBH_StatusTypeDef USBH_LL_SetToggle(USBH_HandleTypeDef *phost, uint8_t pipe, uint8_t toggle)
{
    HCD_HandleTypeDef *p = (HCD_HandleTypeDef *)phost->pData;
    if (p->hc[pipe].ep_is_in) {
        p->hc[pipe].toggle_in = toggle;
    } else {
        p->hc[pipe].toggle_out = toggle;
    }
    return USBH_OK;
}

uint8_t USBH_LL_GetToggle(USBH_HandleTypeDef *phost, uint8_t pipe)
{
    HCD_HandleTypeDef *p = (HCD_HandleTypeDef *)phost->pData;
    return p->hc[pipe].ep_is_in ? p->hc[pipe].toggle_in : p->hc[pipe].toggle_out;
}

void USBH_Delay(uint32_t Delay)
{
    if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
        vTaskDelay(pdMS_TO_TICKS(Delay > 0U ? Delay : 1U));
    } else {
        HAL_Delay(Delay);
    }
}
