#ifndef SERIAL_LINK_H
#define SERIAL_LINK_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

void serial_init(uint32_t baudrate);
void serial_init_rtos(void);
bool serial_read_line(char *out, size_t max_len);
void serial_write_line(const char *line);
void serial_usart2_irq_handler(void);

#endif /* SERIAL_LINK_H */
