#include "events.h"
#include "keymap.h"
#include "systick.h"
#include "keycodes.h"
#include <stddef.h>

#define STRING_CHAR_DELAY_MS 2

#ifndef MACRO_COUNT
#define MACRO_COUNT 0
#endif

#ifndef MACRO_STRING_COUNT
#define MACRO_STRING_COUNT 0
#endif

const uint16_t string_lut[128] = {
    // Control Characters
    ['\b'] = KC_BACKSPACE,
    ['\t'] = KC_TAB,
    ['\n'] = KC_ENTER,
    [0x1B] = KC_ESCAPE,
    [0x7F] = KC_DELETE,

    // Space & Punctuation
    [' ']  = KC_SPACE,
    ['!']  = LSFT(KC_1),
    ['"']  = LSFT(KC_2),
    ['#']  = KC_NONUS_HASH,
    ['$']  = LSFT(KC_4),
    ['%']  = LSFT(KC_5),
    ['&']  = LSFT(KC_7),
    ['\''] = KC_QUOTE,
    ['(']  = LSFT(KC_9),
    [')']  = LSFT(KC_0),
    ['*']  = LSFT(KC_8),
    ['+']  = LSFT(KC_EQUAL),
    [',']  = KC_COMMA,
    ['-']  = KC_MINUS,
    ['.']  = KC_DOT,
    ['/']  = KC_SLASH,

    // Numbers
    ['0']  = KC_0,
    ['1']  = KC_1,
    ['2']  = KC_2,
    ['3']  = KC_3,
    ['4']  = KC_4,
    ['5']  = KC_5,
    ['6']  = KC_6,
    ['7']  = KC_7,
    ['8']  = KC_8,
    ['9']  = KC_9,

    // More Punctuation
    [':']  = LSFT(KC_SEMICOLON),
    [';']  = KC_SEMICOLON,
    ['<']  = LSFT(KC_COMMA),
    ['=']  = KC_EQUAL,
    ['>']  = LSFT(KC_DOT),
    ['?']  = LSFT(KC_SLASH),
    ['@']  = LSFT(KC_QUOTE),

    // Uppercase Letters
    ['A']  = LSFT(KC_A),
    ['B']  = LSFT(KC_B),
    ['C']  = LSFT(KC_C),
    ['D']  = LSFT(KC_D),
    ['E']  = LSFT(KC_E),
    ['F']  = LSFT(KC_F),
    ['G']  = LSFT(KC_G),
    ['H']  = LSFT(KC_H),
    ['I']  = LSFT(KC_I),
    ['J']  = LSFT(KC_J),
    ['K']  = LSFT(KC_K),
    ['L']  = LSFT(KC_L),
    ['M']  = LSFT(KC_M),
    ['N']  = LSFT(KC_N),
    ['O']  = LSFT(KC_O),
    ['P']  = LSFT(KC_P),
    ['Q']  = LSFT(KC_Q),
    ['R']  = LSFT(KC_R),
    ['S']  = LSFT(KC_S),
    ['T']  = LSFT(KC_T),
    ['U']  = LSFT(KC_U),
    ['V']  = LSFT(KC_V),
    ['W']  = LSFT(KC_W),
    ['X']  = LSFT(KC_X),
    ['Y']  = LSFT(KC_Y),
    ['Z']  = LSFT(KC_Z),

    // Brackets, Backslash, Caret, Underscore, Backtick
    ['[']  = KC_LEFT_BRACKET,
    ['\\'] = KC_NONUS_BACKSLASH,
    [']']  = KC_RIGHT_BRACKET,
    ['^']  = LSFT(KC_6),
    ['_']  = LSFT(KC_MINUS),
    ['`']  = KC_GRAVE,

    // Lowercase Letters
    ['a']  = KC_A,
    ['b']  = KC_B,
    ['c']  = KC_C,
    ['d']  = KC_D,
    ['e']  = KC_E,
    ['f']  = KC_F,
    ['g']  = KC_G,
    ['h']  = KC_H,
    ['i']  = KC_I,
    ['j']  = KC_J,
    ['k']  = KC_K,
    ['l']  = KC_L,
    ['m']  = KC_M,
    ['n']  = KC_N,
    ['o']  = KC_O,
    ['p']  = KC_P,
    ['q']  = KC_Q,
    ['r']  = KC_R,
    ['s']  = KC_S,
    ['t']  = KC_T,
    ['u']  = KC_U,
    ['v']  = KC_V,
    ['w']  = KC_W,
    ['x']  = KC_X,
    ['y']  = KC_Y,
    ['z']  = KC_Z,

    // Braces, Pipe, Tilde
    ['{']  = LSFT(KC_LEFT_BRACKET),
    ['|']  = LSFT(KC_NONUS_BACKSLASH),
    ['}']  = LSFT(KC_RIGHT_BRACKET),
    ['~']  = LSFT(KC_GRAVE),
};

typedef struct {
    const uint32_t *ptr;
    const char *str_ptr;
    uint32_t next_tick_ms;
    bool str_release;
} macro_runner_t;

static macro_runner_t runner = {0};

void handle_macro(uint16_t index, key_event_t *oldest) {
    if(oldest->type == EVENT_RELEASE) {
        queue_pop_oldest();
        return;
    }
    if(index < MACRO_COUNT) {
        runner.ptr = macros[index];
        runner.str_ptr = NULL;
        runner.str_release = false;
        runner.next_tick_ms = sys_ticks_ms;
    }
    queue_pop_oldest();
    return;
}

void macro_task(uint32_t current_ms) {
    if(!runner.ptr) return;
    if((int32_t)(current_ms - runner.next_tick_ms) < 0) return;


    if(runner.str_ptr) {
        uint8_t ch = (uint8_t)(*runner.str_ptr);
        if(ch == '\0') {
            runner.str_ptr = NULL;
            runner.str_release = false;
            runner.ptr++;
            return;
        }

        uint16_t kc = (ch < 128) ? string_lut[ch] : 0;
        if(kc == 0) {
            runner.str_ptr++;
            return;
        }

        if(!runner.str_release) {
            queue_push(kc, 0xFF, 0xFF, EVENT_PRESS, current_ms);
            runner.str_release = true;
        } else {
            queue_push(kc, 0xFF, 0xFF, EVENT_RELEASE, current_ms);
            runner.str_release = false;
            runner.str_ptr++;
        }
        runner.next_tick_ms = current_ms + STRING_CHAR_DELAY_MS;
        return;
    }
    

    uint32_t item = *runner.ptr;
    uint8_t op = (uint8_t)(item >> 24);
    uint16_t arg = (uint16_t)(item & 0xFFFF);

    if(op == MACRO_END) {
        runner.ptr = NULL;
        return;
    }

    switch(op) {
        case MACRO_STRING:
            if(arg < MACRO_STRING_COUNT && macro_strings[arg] != NULL) {
                runner.str_ptr = macro_strings[arg];
                runner.str_release = false;
                runner.next_tick_ms = current_ms;
            }
            return;
        case MACRO_PRESS:
            queue_push(arg, 0xFF, 0xFF, EVENT_PRESS, current_ms);
            break;
        case MACRO_RELEASE:
            queue_push(arg, 0xFF, 0xFF, EVENT_RELEASE, current_ms);
            break;
        case MACRO_DELAY:
            runner.next_tick_ms = current_ms + arg;
            break;
    }

    runner.ptr++;
}