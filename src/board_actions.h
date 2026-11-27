#ifndef BOARD_ACTIONS_H
#define BOARD_ACTIONS_H

#include <stdbool.h>
#include <stdint.h>

int board_actions_init(void);
void board_actions_blink(void);
void board_actions_clear(void);
void board_actions_start_count(void);
void board_actions_press_a(void);
bool board_actions_press_b(void);
uint8_t board_actions_get_button_a_presses(void);
uint8_t board_actions_get_button_b_presses(void);

#endif
