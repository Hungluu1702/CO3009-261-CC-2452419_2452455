#ifndef FSM_MANUAL_H
#define FSM_MANUAL_H
/* Manual mode. Entered by fsm_automatic_run (it sets manual_state = MAN_ALL_RED and
 * system_mode = MODE_MANUAL). BTN_SELECT steps through the four combined light states,
 * BTN_MODE leaves to tuning. Does nothing when system_mode != MODE_MANUAL.
 * Main context only; run every 10 ms after button_read. */
void fsm_manual_run(void);
#endif
