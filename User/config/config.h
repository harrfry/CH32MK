#pragma once

#include "pins.h"

#define ROW_PINS {B1, B0, A1, A0}
#define COL_PINS {B7, B6, A7, A6, A5}

#define MATRIX_ROWS 8
#define MATRIX_COLS 5

#define COL2ROW
#define DEBOUNCE 5
#define DEBOUNCE_DEFER_PK

#define SPLIT_KEYBOARD
#define TRANSPORT_USART2

#define MATRIX_ROWS_PER_HALF 4
#define MATRIX_COLS_PER_HALF 5

#define TAPPING_TERM_MS 185
#define MOUSE_KEY_VELOCITY 5

//#define SPLIT_HAND_PIN A5

#define ROW_OFFSET MATRIX_ROWS_PER_HALF

#define MACRO_COUNT 2