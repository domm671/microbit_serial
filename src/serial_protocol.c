#include "board_actions.h"
#include "serial_protocol.h"

#define ATE_PROTOCOL_VERSION 1

static void send_ate_ack(uint8_t command, serial_send_byte_t send_byte)
{
	send_byte(0x5a);
	send_byte(command);
	send_byte(0x00);
}

void serial_protocol_handle(uint8_t command, serial_send_byte_t send_byte)
{
	switch (command) {
	case '1':
		board_actions_blink();
		break;
	case '2':
		board_actions_start_count();
		break;
	case 'V':
		send_ate_ack(command, send_byte);
		send_byte(ATE_PROTOCOL_VERSION);
		break;
	case 'L':
		board_actions_blink();
		send_ate_ack(command, send_byte);
		break;
	case 'C':
		board_actions_clear();
		send_ate_ack(command, send_byte);
		break;
	case 'A':
		send_ate_ack(command, send_byte);
		send_byte(board_actions_get_button_a_presses());
		break;
	case 'B':
		send_ate_ack(command, send_byte);
		send_byte(board_actions_get_button_b_presses());
		break;
	default:
		break;
	}
}

void serial_protocol_count_completed(serial_send_byte_t send_byte)
{
	for (const char *byte = "ok\r\n"; *byte != '\0'; byte++) {
		send_byte(*byte);
	}
}
