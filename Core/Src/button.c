#include "button.h"

static GPIO_TypeDef *const btn_port[NO_OF_BUTTONS] =
    { BTN_1_GPIO_Port, BTN_2_GPIO_Port, BTN_3_GPIO_Port, BTN_4_GPIO_Port };
static const uint16_t btn_pin[NO_OF_BUTTONS] =
    { BTN_1_Pin, BTN_2_Pin, BTN_3_Pin, BTN_4_Pin };

static uint8_t  stable[NO_OF_BUTTONS];      /* debounced level: 1 = pressed */
static uint8_t  diff_count[NO_OF_BUTTONS];  /* consecutive samples that differ from stable[] */
static uint16_t hold[NO_OF_BUTTONS];
static uint8_t  pressed_flag[NO_OF_BUTTONS], long_flag[NO_OF_BUTTONS];

void button_init(void) { button_clear_all(); }

void button_clear_all(void) {
    for (uint8_t i = 0; i < NO_OF_BUTTONS; i++) {
        pressed_flag[i] = 0; long_flag[i] = 0; hold[i] = 0;
    }
}

void button_read(void) {
    for (uint8_t i = 0; i < NO_OF_BUTTONS; i++) {
        uint8_t raw = (HAL_GPIO_ReadPin(btn_port[i], btn_pin[i]) == BUTTON_PRESSED_LEVEL);

        if (raw != stable[i]) {
            /* a new level is accepted only after BUTTON_DEBOUNCE_TICKS samples in a row;
             * any sample equal to the stable level (contact bounce) restarts the count */
            if (++diff_count[i] >= BUTTON_DEBOUNCE_TICKS) {
                stable[i] = raw;
                diff_count[i] = 0;
                hold[i] = 0;
                if (stable[i]) pressed_flag[i] = 1;          // exactly one event per press
            }
        } else {
            diff_count[i] = 0;
            if (stable[i]) {                                 // still held
                if (++hold[i] >= BUTTON_LONG_TICKS) {
                    long_flag[i] = 1;
                    hold[i] = BUTTON_LONG_TICKS - BUTTON_REPEAT_TICKS;
                }
            }
        }
    }
}

uint8_t isButtonPressed(uint8_t i) {
    if (i >= NO_OF_BUTTONS || !pressed_flag[i]) return 0;
    pressed_flag[i] = 0;
    return 1;
}

uint8_t isButtonLongPressed(uint8_t i) {
    if (i >= NO_OF_BUTTONS || !long_flag[i]) return 0;
    long_flag[i] = 0;
    return 1;
}
