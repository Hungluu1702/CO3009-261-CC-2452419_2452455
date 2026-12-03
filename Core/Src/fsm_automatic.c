#include "fsm_automatic.h"
#include "global.h"
#include "traffic_light.h"
#include "software_timer.h"
#include "button.h"

static void stop_phase(void)
{
    cancelTimer(TIMER_AUTO_PHASE);
    traffic_set(ROAD_1, TRAFFIC_RED);
    traffic_set(ROAD_2, TRAFFIC_RED);
    button_clear_all();
}
static void enter_phase(AutomaticState state)
{
    automatic_state = state;

    switch (state) {

    case AUTO_RED1_GREEN2:
        traffic_set(ROAD_1, TRAFFIC_RED);
        traffic_set(ROAD_2, TRAFFIC_GREEN);
        setTimer(TIMER_AUTO_PHASE, active_timing.green_s * 1000U);
        break;

    case AUTO_RED1_AMBER2:
        traffic_set(ROAD_1, TRAFFIC_RED);
        traffic_set(ROAD_2, TRAFFIC_AMBER);
        setTimer(TIMER_AUTO_PHASE, active_timing.amber_s * 1000U);
        break;

    case AUTO_GREEN1_RED2:
        traffic_set(ROAD_2, TRAFFIC_RED);
        traffic_set(ROAD_1, TRAFFIC_GREEN);
        setTimer(TIMER_AUTO_PHASE, active_timing.green_s * 1000U);
        break;

    case AUTO_AMBER1_RED2:
        traffic_set(ROAD_2, TRAFFIC_RED);
        traffic_set(ROAD_1, TRAFFIC_AMBER);
        setTimer(TIMER_AUTO_PHASE, active_timing.amber_s * 1000U);
        break;
    }
}

void fsm_automatic_init(void)
{
    stop_phase();

    system_mode = MODE_AUTOMATIC;
    enter_phase(AUTO_RED1_GREEN2);
}

void fsm_automatic_run(void)
{
    if (system_mode != MODE_AUTOMATIC) return;

    /* A mode press wins even when the phase expires on this tick. */
    if (isButtonPressed(BUTTON_MODE_INDEX)) {
        stop_phase();
        manual_state = MAN_ALL_RED;
        system_mode = MODE_MANUAL;
        return;
    }

    if (!timer_flag[TIMER_AUTO_PHASE]) return;

    switch (automatic_state) {
    case AUTO_RED1_GREEN2: enter_phase(AUTO_RED1_AMBER2); break;
    case AUTO_RED1_AMBER2: enter_phase(AUTO_GREEN1_RED2); break;
    case AUTO_GREEN1_RED2: enter_phase(AUTO_AMBER1_RED2); break;
    case AUTO_AMBER1_RED2: enter_phase(AUTO_RED1_GREEN2); break;
    }
}
