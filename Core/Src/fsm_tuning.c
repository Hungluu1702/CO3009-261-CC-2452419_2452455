#include "fsm_tuning.h"
#include "fsm_automatic.h"
#include "global.h"
#include "button.h"
#include "software_timer.h"
#include "traffic_light.h"
#include "lcd.h"
#include <stdio.h>

#define TIMER_TUNE_MESSAGE  1U      /* software timer 1 (global.h only names timer 0) */
#define MESSAGE_MS          2000U
#define TIMER_TUNE_BLINK    2U      /* software timer 2: blink of the colour being tuned */
#define BLINK_MS            500U    /* on 0.5 s, off 0.5 s = 1 Hz */

static uint8_t redraw = 1;
static uint8_t blink_on = 1;

/* The colour being tuned blinks on the lights of BOTH roads (indicator only: the lights are not
 * controlling traffic in tuning mode). If your lecturer treats two green lights at any moment as
 * a violation, set TUNE_GREEN_BOTH_ROADS to 0: green then blinks on road 1 only, road 2 stays dark. */
#define TUNE_GREEN_BOTH_ROADS  1

static TrafficColor tuned_color(void)
{
    switch (tuning_state) {
    case TUNE_GREEN: return TRAFFIC_GREEN;
    case TUNE_AMBER: return TRAFFIC_AMBER;
    default:         return TRAFFIC_RED;
    }
}

static void blink_apply(void)
{
    TrafficColor c = blink_on ? tuned_color() : TRAFFIC_OFF;
    if (tuning_state == TUNE_GREEN && !TUNE_GREEN_BOTH_ROADS) {
        traffic_set(ROAD_2, TRAFFIC_OFF);
    } else {
        traffic_set(ROAD_2, c);
    }
    traffic_set(ROAD_1, c);
}

static void blink_restart(void)             /* show the new colour at once, then blink */
{
    blink_on = 1;
    blink_apply();
    setTimer(TIMER_TUNE_BLINK, BLINK_MS);
}

static void blink_service(void)
{
    if (timer_flag[TIMER_TUNE_BLINK]) {
        blink_on = !blink_on;
        blink_apply();
        setTimer(TIMER_TUNE_BLINK, BLINK_MS);
    }
}

static void blink_stop(void)                /* steady red */
{
    cancelTimer(TIMER_TUNE_BLINK);
    (void)traffic_set_pair(TRAFFIC_RED, TRAFFIC_RED);
}

static void show(const char *l1, const char *l2)
{
    char b[24];
    snprintf(b, sizeof(b), "%-16s", l1); lcd_set_cursor(0, 0); lcd_print(b);
    snprintf(b, sizeof(b), "%-16s", l2); lcd_set_cursor(1, 0); lcd_print(b);
}

TuningError fsm_tuning_check(const TrafficTiming *t)
{
    if (t->red_s   < TRAFFIC_MIN_SECONDS || t->red_s   > TRAFFIC_MAX_SECONDS ||
        t->green_s < TRAFFIC_MIN_SECONDS || t->green_s > TRAFFIC_MAX_SECONDS ||
        t->amber_s < TRAFFIC_MIN_SECONDS || t->amber_s > TRAFFIC_MAX_SECONDS) {
        return TUNE_ERROR_RANGE;                                              /* C2 */
    }
    if ((uint32_t)t->red_s != (uint32_t)t->green_s + t->amber_s) {
        return TUNE_ERROR_RELATION;                                           /* C1 */
    }
    return TUNE_ERROR_NONE;
}

void fsm_tuning_enter(void)
{
    (void)traffic_set_pair(TRAFFIC_RED, TRAFFIC_RED);   /* lights stay red while tuning */
    cancelTimer(TIMER_AUTO_PHASE);
    cancelTimer(TIMER_TUNE_MESSAGE);
    button_clear_all();
    draft_timing = active_timing;
    tuning_error = TUNE_ERROR_NONE;
    tuning_state = TUNE_RED;
    system_mode  = MODE_TUNING;
    lcd_clear();
    redraw = 1;
    blink_restart();                        /* red starts blinking */
}

static void draw_value(const char *name, uint16_t v)
{
    char l2[24];
    snprintf(l2, sizeof(l2), "Value: %02u s", (unsigned)v);
    show(name, l2);
}

/* BTN_PLUS / BTN_MINUS (press or long-press repeat) change *v; saturate at 1 and 99. */
static void edit(uint16_t *v)
{
    if (isButtonPressed(BUTTON_PLUS_INDEX) || isButtonLongPressed(BUTTON_PLUS_INDEX)) {
        if (*v < TRAFFIC_MAX_SECONDS) { (*v)++; redraw = 1; }
    }
    if (isButtonPressed(BUTTON_MINUS_INDEX) || isButtonLongPressed(BUTTON_MINUS_INDEX)) {
        if (*v > TRAFFIC_MIN_SECONDS) { (*v)--; redraw = 1; }
    }
}

static void confirm(void)
{
    TuningError e = fsm_tuning_check(&draft_timing);
    if (e == TUNE_ERROR_NONE) {
        active_timing = draft_timing;
        cancelTimer(TIMER_TUNE_MESSAGE);
        cancelTimer(TIMER_TUNE_BLINK);
        fsm_automatic_init();               /* new durations used from the first cycle */
        redraw = 1;
    } else {
        tuning_error = e;
        draft_timing = active_timing;       /* restore the last valid values */
        tuning_state = TUNE_REVIEW;
        blink_stop();                       /* lights steady red while INVALID is shown */
        setTimer(TIMER_TUNE_MESSAGE, MESSAGE_MS);
        show("INVALID", (e == TUNE_ERROR_RANGE) ? "Range 1-99 s" : "Need R=G+A");
    }
}

void fsm_tuning_run(void)
{
    if (system_mode != MODE_TUNING) {
        redraw = 1;
        return;
    }

    switch (tuning_state) {
    case TUNE_RED:
        if (redraw) { draw_value("TUNE RED", draft_timing.red_s); redraw = 0; }
        edit(&draft_timing.red_s);
        blink_service();
        if (isButtonPressed(BUTTON_SELECT_INDEX)) { tuning_state = TUNE_GREEN; redraw = 1; blink_restart(); }
        else if (isButtonPressed(BUTTON_MODE_INDEX)) confirm();
        break;

    case TUNE_GREEN:
        if (redraw) { draw_value("TUNE GREEN", draft_timing.green_s); redraw = 0; }
        edit(&draft_timing.green_s);
        blink_service();
        if (isButtonPressed(BUTTON_SELECT_INDEX)) { tuning_state = TUNE_AMBER; redraw = 1; blink_restart(); }
        else if (isButtonPressed(BUTTON_MODE_INDEX)) confirm();
        break;

    case TUNE_AMBER:
        if (redraw) { draw_value("TUNE AMBER", draft_timing.amber_s); redraw = 0; }
        edit(&draft_timing.amber_s);
        blink_service();
        if (isButtonPressed(BUTTON_SELECT_INDEX)) { tuning_state = TUNE_RED; redraw = 1; blink_restart(); }
        else if (isButtonPressed(BUTTON_MODE_INDEX)) confirm();
        break;

    case TUNE_REVIEW:                       /* error shown for 2 s, buttons ignored */
        button_clear_all();
        if (timer_flag[TIMER_TUNE_MESSAGE]) {
            cancelTimer(TIMER_TUNE_MESSAGE);
            tuning_error = TUNE_ERROR_NONE;
            tuning_state = TUNE_RED;
            redraw = 1;
            blink_restart();
        }
        break;

    default:
        fsm_tuning_enter();
        break;
    }
}
