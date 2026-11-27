#ifndef SERIAL_PROTOCOL_H
#define SERIAL_PROTOCOL_H

#include <stdint.h>

typedef void (*serial_send_byte_t)(uint8_t byte);

void serial_protocol_handle(uint8_t command, serial_send_byte_t send_byte);
void serial_protocol_count_completed(serial_send_byte_t send_byte);

#endif
