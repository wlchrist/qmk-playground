#pragma once

#include <stdbool.h>
#include <stdint.h>

void lighting_handle_keypress(uint8_t row, uint8_t col);
void lighting_set_fn_active(bool active);
void lighting_set_fn_locked(bool locked);
void lighting_post_init(void);
void lighting_wakeup_init(void);
bool lighting_rgb_matrix_indicators(void);
