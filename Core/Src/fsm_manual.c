#include "fsm_manual.h"
#include "fsm_tuning.h"
#include "global.h"
#include "button.h"
#include "traffic_light.h"
#include "lcd.h"
#include <stdio.h>

static uint8_t redraw = 1;    /* draw the screen of the current state once */

static void show(const char *l1, const char *l2)
{
    char b[24];
    snprintf(b, sizeof(b), "%-16s", l1); lcd_set_cursor(0, 0); lcd_print(b);
    snprintf(b, sizeof(b), "%-16s", l2); lcd_set_cursor(1, 0); lcd_print(b);
}

static void next(ManualState s)
{
    manual_state = s;
    redraw = 1;
}

static void draw(void)
{
    /* traffic_set_pair only accepts pairs with at least one red road and writes both
     * roads in a single GPIO write, so two greens are impossible. */
    switch (manual_state) {
    case MAN_ALL_RED:
        lcd_clear();
        (void)traffic_set_pair(TRAFFIC_RED, TRAFFIC_RED);
        show("MODE: MANUAL", "R1:RED   R2:RED");
        break;
    case MAN_RED1_GREEN2:
        (void)traffic_set_pair(TRAFFIC_RED, TRAFFIC_GREEN);
        show("MODE: MANUAL", "R1:RED  R2:GREEN");
        break;
    case MAN_RED1_AMBER2:
        (void)traffic_set_pair(TRAFFIC_RED, TRAFFIC_AMBER);
        show("MODE: MANUAL", "R1:RED  R2:AMBER");
        break;
    case MAN_GREEN1_RED2:
        (void)traffic_set_pair(TRAFFIC_GREEN, TRAFFIC_RED);
        show("MODE: MANUAL", "R1:GREEN R2:RED");
        break;
    case MAN_AMBER1_RED2:
        (void)traffic_set_pair(TRAFFIC_AMBER, TRAFFIC_RED);
        show("MODE: MANUAL", "R1:AMBER R2:RED");
        break;
    }
}

void fsm_manual_run(void)
{
    if (system_mode != MODE_MANUAL) {
        redraw = 1;                         /* next entry draws its first screen */
        return;
    }

    /* BTN_MODE wins from every state: manual -> tuning (lights go red in fsm_tuning_enter). */
    if (isButtonPressed(BUTTON_MODE_INDEX)) {
        fsm_tuning_enter();
        redraw = 1;
        return;
    }

    if (manual_state > MAN_AMBER1_RED2) {   /* corrupted state: fall back to all red */
        next(MAN_ALL_RED);
    }

    if (redraw) {
        draw();
        redraw = 0;
    }

    if (isButtonPressed(BUTTON_SELECT_INDEX)) {
        switch (manual_state) {
        case MAN_ALL_RED:       next(MAN_RED1_GREEN2); break;
        case MAN_RED1_GREEN2:   next(MAN_RED1_AMBER2); break;
        case MAN_RED1_AMBER2:   next(MAN_GREEN1_RED2); break;
        case MAN_GREEN1_RED2:   next(MAN_AMBER1_RED2); break;
        case MAN_AMBER1_RED2:   next(MAN_RED1_GREEN2); break;
        }
    }
}
