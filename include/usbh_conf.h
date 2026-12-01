#ifndef __USBH_CONF__H__
#define __USBH_CONF__H__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stm32f2xx.h"
#include "stm32f2xx_hal.h"
#include "FreeRTOS.h"

#define USBH_MAX_NUM_ENDPOINTS      2U
#define USBH_MAX_NUM_INTERFACES     2U
#define USBH_MAX_NUM_CONFIGURATION  1U
#define USBH_KEEP_CFG_DESCRIPTOR    1U
#define USBH_MAX_NUM_SUPPORTED_CLASS 1U
#define USBH_MAX_SIZE_CONFIGURATION 256U
#define USBH_MAX_DATA_BUFFER        512U
#define USBH_DEBUG_LEVEL            0U
#define USBH_USE_OS                 0U

#define USBH_malloc   pvPortMalloc
#define USBH_free     vPortFree
#define USBH_memset   memset
#define USBH_memcpy   memcpy

#if (USBH_DEBUG_LEVEL > 0U)
  #define USBH_UsrLog(...)
  #define USBH_ErrLog(...)
  #define USBH_DbgLog(...)
#else
  #define USBH_UsrLog(...)
  #define USBH_ErrLog(...)
  #define USBH_DbgLog(...)
#endif

#endif /* __USBH_CONF__H__ */
