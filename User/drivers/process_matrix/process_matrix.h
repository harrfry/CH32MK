#pragma once
#include "config.h"
#include "stdbool.h"

void process_matrix_changed(volatile bool matrix_debounced[MATRIX_ROWS][MATRIX_COLS], bool matrix_debounced_prev[MATRIX_ROWS][MATRIX_COLS]);
extern uint16_t active_keys[MATRIX_ROWS][MATRIX_COLS];