#include "process_keymap.h"
#include "process_matrix.h"
#include "keycodes.h"
#include "usb.h"
#include "events.h"
#include "layers.h"
#include "layer_tap.h"
#include "mod_tap.h"
#include "mouse.h"
#include "macro.h"
#include <stdio.h>

void enter_bootloader(void) {
    // 1. Enable PWR and BKP clocks on APB1
    RCC->APB1PCENR |= RCC_APB1Periph_BKP | RCC_APB1Periph_PWR;
    (void)RCC->APB1PCENR;

    // 2. Disable backup domain write protection
    PWR->CTLR |= (1 << 8);
    (void)PWR->CTLR;

    // 3. Write 'bL' magic value to BKP->DATAR10
    BKP->DATAR10 = 0x624c;
    while (BKP->DATAR10 != 0x624c) {
        BKP->DATAR10 = 0x624c;
    }
    NVIC_SystemReset();
    while (1);
}


void process_keyboard_queue(void) {
    if(queue_is_empty()) return;

    key_event_t *oldest = queue_peek_oldest();
    
    
    bool from_macro = (oldest->matrix_row == 0xFF);

    if(!from_macro) {

        uint16_t keycode_check = get_effective_keycode(oldest->matrix_row, oldest->matrix_col);

        if(oldest->type == EVENT_PRESS) {
            oldest->keycode = keycode_check;
            active_keys[oldest->matrix_row][oldest->matrix_col] = keycode_check;
        } else {
            oldest->keycode = active_keys[oldest->matrix_row][oldest->matrix_col];
        }

    }
    

    uint8_t keycode_action = (oldest->keycode >> 12);
    uint8_t action_info = ((oldest->keycode >> 8) & 0x0F);
    uint8_t keycode = (uint8_t)(oldest->keycode);
    uint16_t macro_index = (oldest->keycode & 0x0FFF);
    

    switch(keycode_action) {
        case ACT_NORMAL:
            if(oldest->type == EVENT_PRESS) {
                add_to_keyboard_report(keycode);
            } else {
                remove_from_keyboard_report(keycode);
            }
            queue_pop_oldest();
            break;
        case ACT_MODIFIER:
            if(oldest->type == EVENT_PRESS) {
                add_modifier_to_report(keycode);
            } else {
                remove_modifier_from_report(keycode);
            }
            queue_pop_oldest();
            break;
        case ACT_LAYER_MO:
            if(oldest->type == EVENT_PRESS) {
                layer_on(action_info);
            } else {
                layer_off(action_info);
            }
            queue_pop_oldest();
            break;
        case ACT_LAYER_TG:
            if(oldest->type == EVENT_PRESS) {
                layer_toggle(action_info);
            }
            queue_pop_oldest();
            break;
        case ACT_LAYER_TAP:
            handle_layer_tap(oldest);
            break;
        case ACT_MOD_TAP:
            handle_mod_tap(oldest);
            break;
        case ACT_MOUSE_BUTTON:
            handle_mouse_button(oldest);
            break;
        case ACT_MOUSE_MOVEMENT:
            handle_mouse_movement(oldest);
            queue_pop_oldest();
            break;
        case ACT_MOD_AND_KEYCODE:
            if(oldest->type == EVENT_PRESS) {
                add_modifier_to_report(get_mod_mask(action_info));
                add_to_keyboard_report(keycode);
            } else {
                remove_modifier_from_report(get_mod_mask(action_info));
                remove_from_keyboard_report(keycode);
            }
            queue_pop_oldest();
            break;
        case ACT_MACRO:
            handle_macro(macro_index, oldest);
            break;
        case ACT_CONSUMER:
            if(oldest->type == EVENT_PRESS) {
                set_consumer_report(macro_index);
            } else {
                set_consumer_report(0);
            }
            queue_pop_oldest();
            break;
        case ACT_BOOT:
            enter_bootloader();
            break;


        default:
            queue_pop_oldest();
            break;
    }
}