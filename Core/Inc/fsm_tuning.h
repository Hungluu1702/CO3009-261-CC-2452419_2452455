#ifndef FSM_TUNING_H
#define FSM_TUNING_H

#include "global.h"

/* Timing adjustment mode. Edits go to draft_timing and are checked only on BTN_MODE:
 *   C2  every value 1..99                      -> TUNE_ERROR_RANGE
 *   C1  red = green + amber                    -> TUNE_ERROR_RELATION
 *   C3  amber <= green                         -> TUNE_ERROR_RELATION (stricter than fsm_automatic)
 * Valid: active_timing = draft_timing, then fsm_automatic_init() restarts automatic mode.
 * Invalid: draft_timing restored, TUNE_REVIEW shows the error for 2 s, buttons ignored.
 * Does nothing when system_mode != MODE_TUNING. Main context only; run every 10 ms. */
void fsm_tuning_run(void);

/* Called by fsm_manual_run when leaving manual mode. */
void fsm_tuning_enter(void);

/* Returns TUNE_ERROR_NONE if valid. */
TuningError fsm_tuning_check(const TrafficTiming *t);

#endif
