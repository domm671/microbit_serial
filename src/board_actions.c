#include <errno.h>

#include <zephyr/device.h>
#include <zephyr/display/mb_display.h>
#include <zephyr/sys/time_units.h>

#include "board_actions.h"

#define BLINK_FRAME_MS 250
#define MAX_COUNT 5

static const struct mb_image blink_frames[] = {
	{ .row = { 0x1f, 0x1f, 0x1f, 0x1f, 0x1f } },
	{ .row = { 0, 0, 0, 0, 0 } },
};

static struct mb_display *display;
/* Zero means no counting round is active. */
static uint8_t count;
static uint8_t button_a_presses;
static uint8_t button_b_presses;

int board_actions_init(void)
{
	if (!device_is_ready(DEVICE_DT_GET(DT_CHOSEN(zephyr_display)))) {
		return -ENODEV;
	}

	display = mb_display_get();
	return 0;
}

void board_actions_blink(void)
{
	count = 0;
	mb_display_image(display, MB_DISPLAY_MODE_SINGLE | MB_DISPLAY_FLAG_LOOP,
			 BLINK_FRAME_MS, blink_frames, ARRAY_SIZE(blink_frames));
}

void board_actions_clear(void)
{
	count = 0;
	button_a_presses = 0;
	button_b_presses = 0;
	mb_display_stop(display);
}

void board_actions_start_count(void)
{
	count = 1;
	mb_display_print(display, MB_DISPLAY_MODE_SINGLE, SYS_FOREVER_MS, "%d", count);
}

void board_actions_press_a(void)
{
	if (button_a_presses < UINT8_MAX) {
		button_a_presses++;
	}
	if (count > 0 && count < MAX_COUNT) {
		count++;
		mb_display_print(display, MB_DISPLAY_MODE_SINGLE, SYS_FOREVER_MS, "%d", count);
	}
}

bool board_actions_press_b(void)
{
	if (button_b_presses < UINT8_MAX) {
		button_b_presses++;
	}
	if (count != MAX_COUNT) {
		return false;
	}
	count = 0;
	return true;
}

uint8_t board_actions_get_button_a_presses(void)
{
	return button_a_presses;
}

uint8_t board_actions_get_button_b_presses(void)
{
	return button_b_presses;
}
