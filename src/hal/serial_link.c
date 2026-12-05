#include "serial_link.h"
#include "board_pins.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include <string.h>

#define RX_RING_SIZE 1024U

static UART_HandleTypeDef huart2;
static SemaphoreHandle_t  s_tx_mutex = NULL;
static volatile uint8_t   s_rx_ring[RX_RING_SIZE];
static volatile uint16_t  s_rx_head = 0U;
static volatile uint16_t  s_rx_tail = 0U;

void serial_usart2_irq_handler(void)
{
    uint32_t sr = USART2->SR;
    if (sr & (USART_SR_RXNE | USART_SR_ORE | USART_SR_FE | USART_SR_NE)) {
        uint8_t ch = (uint8_t)(USART2->DR & 0xFFU);
        if (sr & USART_SR_RXNE) {
            uint16_t next = (uint16_t)((s_rx_head + 1U) % RX_RING_SIZE);
            if (next != s_rx_tail) {
                s_rx_ring[s_rx_head] = ch;
                s_rx_head = next;
            }
        }
    }
}

void serial_init(uint32_t baudrate)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_USART2_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};
    gpio.Pin       = PC_UART_TX_PIN | PC_UART_RX_PIN;
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_PULLUP;
    gpio.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(GPIOA, &gpio);

    huart2.Instance          = USART2;
    huart2.Init.BaudRate     = baudrate;
    huart2.Init.WordLength   = UART_WORDLENGTH_8B;
    huart2.Init.StopBits     = UART_STOPBITS_1;
    huart2.Init.Parity       = UART_PARITY_NONE;
    huart2.Init.Mode         = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&huart2);

    __HAL_UART_ENABLE_IT(&huart2, UART_IT_RXNE);
    HAL_NVIC_SetPriority(USART2_IRQn, 6U, 0U);
    HAL_NVIC_EnableIRQ(USART2_IRQn);
}

void serial_init_rtos(void)
{
    if (s_tx_mutex == NULL) {
        s_tx_mutex = xSemaphoreCreateMutex();
    }
}

bool serial_read_line(char *out, size_t max_len)
{
    if (out == NULL || max_len < 2U) {
        return false;
    }

    uint16_t scan = s_rx_tail;
    bool found_nl = false;
    while (scan != s_rx_head) {
        if (s_rx_ring[scan] == '\n') {
            found_nl = true;
            break;
        }
        scan = (uint16_t)((scan + 1U) % RX_RING_SIZE);
    }

    if (!found_nl) {
        return false;
    }

    size_t pos = 0U;
    while (s_rx_tail != s_rx_head) {
        uint8_t ch = s_rx_ring[s_rx_tail];
        s_rx_tail = (uint16_t)((s_rx_tail + 1U) % RX_RING_SIZE);
        if (ch == '\n') {
            break;
        }
        if (ch != '\r' && pos < (max_len - 1U)) {
            out[pos++] = (char)ch;
        }
    }
    out[pos] = '\0';
    return (pos > 0U);
}

void serial_write_line(const char *line)
{
    if (line == NULL) { return; }
    size_t len = strlen(line);
    bool locked = false;
    if (s_tx_mutex != NULL && xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
        if (xSemaphoreTake(s_tx_mutex, pdMS_TO_TICKS(50)) != pdTRUE) {
            return;
        }
        locked = true;
    }

    if (len > 0U && len < 255U) {
        uint8_t buf[256];
        memcpy(buf, line, len);
        buf[len] = (uint8_t)'\n';
        (void)HAL_UART_Transmit(&huart2, buf, (uint16_t)(len + 1U), 50U);
    } else {
        if (len > 0U) {
            (void)HAL_UART_Transmit(&huart2, (uint8_t *)line, (uint16_t)len, 50U);
        }
        uint8_t nl = '\n';
        (void)HAL_UART_Transmit(&huart2, &nl, 1U, 10U);
    }

    if (locked) {
        (void)xSemaphoreGive(s_tx_mutex);
    }
}
