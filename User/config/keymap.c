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
    {k05, k06, k07, k08, k09}, \
    {k15, k16, k17, k18, k19}, \
    {k25, k26, k27, k28, k29}, \
    {k31, KC_NONE, k35, k36, k37} \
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
        KC_Q, HRM_A, HRM_R, HRM_S, HRM_T, KC_G, KC_M, HRM_N, HRM_E, HRM_I, HRM_O, KC_QUOTE,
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
                KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
                            KC_TRNS, KC_TRNS, KC_TRNS, KC_ENTER, KC_BACKSPACE, KC_TRNS
    ),
    [_MOUSE] = LAYOUT(
                KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
        KC_TRNS, KC_LGUI, KC_LALT, KC_LCTL, KC_LSFT, KC_TRNS, KC_TRNS, MS_LEFT, MS_DOWN, MS_UP, MS_RIGHT, KC_TRNS,
                KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
                            KC_TRNS, KC_TRNS, KC_TRNS, MS_BTN1, MS_BTN2, MS_BTN3
    )
};

const uint32_t macro1[] = {
    TAP(KC_G), TAP(KC_I), TAP(KC_T), TAP(KC_SPACE), TAP(KC_A), TAP(KC_D), TAP(KC_D),
    TAP(KC_SPACE), TAP(KC_DOT), TAP(KC_SPACE), TAP(LSFT(KC_7)), TAP(LSFT(KC_7)), 
    TAP(KC_SPACE), TAP(KC_G), TAP(KC_I), TAP(KC_T), TAP(KC_SPACE), TAP(KC_C), TAP(KC_O),
    TAP(KC_M), TAP(KC_M), TAP(KC_I), TAP(KC_T), TAP(KC_SPACE), TAP(LSFT(KC_2)),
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