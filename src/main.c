#include <errno.h>

#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>

#include "board_actions.h"
#include "serial_protocol.h"

#define BUTTONS_NODE DT_PARENT(DT_ALIAS(sw0))

static const struct device *const uart = DEVICE_DT_GET(DT_NODELABEL(uart0));

/* 按键事件编号放在字节范围外，避免和 UART 字节冲突。 */
enum {
	EVENT_BUTTON_A = 256,
	EVENT_BUTTON_B,
};

/* shortcut: 工位逐命令收发。若改为批量发送，补充流控以避免队列溢出。 */
K_MSGQ_DEFINE(pending_events, sizeof(uint16_t), 16, 4);

static void uart_rx(const struct device *dev, void *user_data)
{
	uint8_t byte;

	ARG_UNUSED(user_data);
	uart_irq_update(dev);
	if (uart_irq_rx_ready(dev) <= 0) {
		return;
	}

	while (uart_fifo_read(dev, &byte, 1) == 1) {
		uint16_t event = byte;

		if (byte != '\r' && byte != '\n') {
			k_msgq_put(&pending_events, &event, K_NO_WAIT);
		}
	}
}

static void button_pressed(struct input_event *input, void *user_data)
{
	uint16_t event;

	ARG_UNUSED(user_data);
	if (input->type != INPUT_EV_KEY || input->value != 1) {
		return;
	}

	switch (input->code) {
	case INPUT_KEY_A:
		event = EVENT_BUTTON_A;
		break;
	case INPUT_KEY_B:
		event = EVENT_BUTTON_B;
		break;
	default:
		return;
	}
	k_msgq_put(&pending_events, &event, K_NO_WAIT);
}

INPUT_CALLBACK_DEFINE(DEVICE_DT_GET(BUTTONS_NODE), button_pressed, NULL);

static void send_byte(uint8_t byte)
{
	uart_poll_out(uart, byte);
}

static void handle_event(uint16_t event)
{
	switch (event) {
	case EVENT_BUTTON_A:
		board_actions_press_a();
		break;
	case EVENT_BUTTON_B:
		if (board_actions_press_b()) {
			serial_protocol_count_completed(send_byte);
		}
		break;
	default:
		serial_protocol_handle(event, send_byte);
		break;
	}
}

int main(void)
{
	uint16_t event;
	int ret;

	if (!device_is_ready(uart) || !device_is_ready(DEVICE_DT_GET(BUTTONS_NODE))) {
		return -ENODEV;
	}

	ret = board_actions_init();
	if (ret < 0) {
		return ret;
	}

	ret = uart_irq_callback_user_data_set(uart, uart_rx, NULL);
	if (ret < 0) {
		return ret;
	}
	uart_irq_rx_enable(uart);

	while (k_msgq_get(&pending_events, &event, K_FOREVER) == 0) {
		handle_event(event);
	}

	return 0;
}
