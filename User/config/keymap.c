#include "config.h"
#include "keycodes.h"

#define LAYOUT( \
         k00, k01, k02, k03, k04, k05, k06, k07, k08, k09, \
    k30, k10, k11, k12, k13, k14, k15, k16, k17, k18, k19, k31, \
         k20, k21, k22, k23, k24, k25, k26, k27, k28, k29, \
                   k32, k33, k34, k35, k36, k37 \
) \
{ \
    {k00, k01, k02, k03, k04}, \
    {k10, k11, k12, k13, k14}, \
    {k20, k21, k22, k23, k24}, \
    {k30, KC_NONE, k32, k33, k34}, \
    {k09, k08, k07, k06, k05}, \
    {k19, k18, k17, k16, k15}, \
    {k29, k28, k27, k26, k25}, \
    {k31, KC_NONE, k37, k36, k35} \
} \

#define HRM_A MT(MOD_LGUI, KC_A)
#define HRM_R MT(MOD_LALT, KC_R)
#define HRM_S MT(MOD_LCTL, KC_S)
#define HRM_T MT(MOD_LSFT, KC_T)

#define HRM_N MT(MOD_RSFT, KC_N)
#define HRM_E MT(MOD_RCTL, KC_E)
#define HRM_I MT(MOD_LALT,   KC_I)
#define HRM_O MT(MOD_LGUI,   KC_O)

enum {
    _BASE = 0,
    _MEDIA,
    _NAV,
    _MOUSE,
    _SYM,
    _NUM,
    _FUN
};

#define LT_ESC LT(_MEDIA, KC_ESCAPE)
#define LT_TAB LT(_NAV, KC_TAB)
#define LT_SPC LT(_MOUSE, KC_SPACE)

#define LT_ENT LT(_SYM, KC_ENTER)
#define LT_BSP LT(_NUM, KC_BACKSPACE)
#define LT_DEL LT(_FUN, KC_DELETE)

const uint16_t keymap[][MATRIX_ROWS][MATRIX_COLS] = {
    [_BASE] = LAYOUT(
                KC_Q, KC_W, KC_F, KC_P, KC_B, KC_J, KC_L, KC_U, KC_Y, KC_QUOTE,
        MACRO(0), HRM_A, HRM_R, HRM_S, HRM_T, KC_G, KC_M, HRM_N, HRM_E, HRM_I, HRM_O, KC_QUOTE,
                KC_Z, KC_X, KC_C, KC_D, KC_V, KC_K, KC_H, KC_COMMA, KC_DOT, KC_SLASH,
                        LT_ESC, LT_TAB, LT_SPC, LT_ENT, LT_BSP, LT_DEL
    ),
    [_MEDIA] = LAYOUT(
                 KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
        KC_TRNS, KC_PREV, KC_VOLDN, KC_MUTE, KC_VOLUP, KC_NEXT, KC_PREV, KC_VOLDN, KC_MUTE, KC_VOLUP, KC_NEXT, KC_TRNS,
                 KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, 
                                    KC_TRNS, KC_PP, KC_STOP, KC_STOP, KC_PP, KC_TRNS
    ),
    [_NAV] = LAYOUT(
                KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
         KC_TRNS, KC_LGUI, KC_LALT, KC_LCTL, KC_LSFT, KC_TRNS, KC_CAPS_LOCK, KC_LEFT, KC_DOWN, KC_UP, KC_RIGHT, KC_TRNS,
                KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_INSERT, KC_HOME, KC_PAGE_DOWN, KC_PAGE_UP, KC_END,
                            KC_TRNS, KC_TRNS, KC_TRNS, KC_ENTER, KC_BACKSPACE, KC_TRNS
    ),
    [_MOUSE] = LAYOUT(
                KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
        KC_TRNS, KC_LGUI, KC_LALT, KC_LCTL, KC_LSFT, KC_TRNS, KC_TRNS, MS_LEFT, MS_DOWN, MS_UP, MS_RIGHT, KC_TRNS,
                KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
                            KC_TRNS, KC_TRNS, KC_TRNS, MS_BTN1, MS_BTN2, MS_BTN3
    ),
    [_SYM] = LAYOUT(
                LSFT(KC_LEFT_BRACKET), LSFT(KC_7), LSFT(KC_8), LSFT(KC_9), LSFT(KC_RIGHT_BRACKET), KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
        KC_TRNS, LSFT(KC_SEMICOLON), LSFT(KC_4), LSFT(KC_5), LSFT(KC_6), LSFT(KC_EQUAL), KC_TRNS, KC_RSFT, KC_RCTL, KC_LALT, KC_LGUI, KC_TRNS,
                KC_NONUS_HASH, LSFT(KC_1), LSFT(KC_2), LSFT(KC_3), LSFT(KC_NONUS_BACKSLASH), KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
                        LSFT(KC_9), LSFT(KC_0), LSFT(KC_MINUS), KC_TRNS, KC_TRNS, KC_TRNS
    ),
    [_NUM] = LAYOUT(
                KC_LEFT_BRACKET, KC_7, KC_8, KC_9, KC_RIGHT_BRACKET, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
        KC_TRNS, KC_SEMICOLON, KC_4, KC_5, KC_6, KC_EQUAL, KC_TRNS, KC_RSFT, KC_RCTL, KC_LALT, KC_LGUI, KC_TRNS,
                KC_GRAVE, KC_1, KC_2, KC_3, KC_NONUS_BACKSLASH, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
                        KC_DOT, KC_0, KC_MINUS, KC_TRNS, KC_TRNS, KC_TRNS
    ),
    [_FUN] = LAYOUT(
                    KC_F12, KC_F7, KC_F8, KC_F9, KC_PRINT_SCREEN, KC_BOOT, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
        KC_TRNS, KC_F11, KC_F4, KC_F5, KC_F6, KC_SCROLL_LOCK, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
                    KC_F10, KC_F1, KC_F2, KC_F3, KC_PAUSE, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
                                    KC_MENU, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS
    )
};

const uint32_t macro1[] = {
    TAP(KC_G), TAP(KC_I), TAP(KC_T), TAP(KC_SPACE), TAP(KC_A), TAP(KC_D), TAP(KC_D),
    TAP(KC_SPACE), TAP(KC_DOT), TAP(KC_SPACE), TAP(LSFT(KC_7)), TAP(LSFT(KC_7)), 
    TAP(KC_SPACE), TAP(KC_G), TAP(KC_I), TAP(KC_T), TAP(KC_SPACE), TAP(KC_C), TAP(KC_O),
    TAP(KC_M), TAP(KC_M), TAP(KC_I), TAP(KC_T), TAP(KC_SPACE), TAP(KC_MINUS), TAP(KC_M), TAP(KC_SPACE), TAP(LSFT(KC_2)),
    TAP(LSFT(KC_2)), TAP(KC_LEFT), END
};

const uint32_t macro_lsft_lctl[] = {
    PRESS(KC_LSFT), PRESS(KC_LCTL), PRESS(KC_C), RELEASE(KC_LSFT), 
    DELAY(5), RELEASE(KC_LCTL), RELEASE(KC_C)
};

//const uint32_t macro1[] = {TAP(KC_H), TAP(KC_E), TAP(KC_L), TAP(KC_L), TAP(KC_O), END};
const uint32_t * const macros[MACRO_COUNT] = {
    [0] = macro1,
    [1] = macro_lsft_lctl
};