#include "stm32f2xx_hal.h"
#include "stm32f2xx_it.h"
#include "FreeRTOS.h"
#include "task.h"
#include "lvgl.h"
#include "hal/led_ws2812.h"
#include "hal/serial_link.h"
#include "hal/storage_usb.h"

extern void xPortSysTickHandler(void);

void NMI_Handler(void) {}

void HardFault_Handler(void)
{
    while (1) {}
}

void MemManage_Handler(void)
{
    while (1) {}
}

void BusFault_Handler(void)
{
    while (1) {}
}

void UsageFault_Handler(void)
{
    while (1) {}
}

void DebugMon_Handler(void) {}

void SysTick_Handler(void)
{
    HAL_IncTick();
    lv_tick_inc(1);
    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
        xPortSysTickHandler();
    }
}

void DMA1_Stream5_IRQHandler(void)
{
    led_dma_irq_handler();
}

void USART2_IRQHandler(void)
{
    serial_usart2_irq_handler();
}

void OTG_FS_IRQHandler(void)
{
    storage_usb_irq_handler();
}
