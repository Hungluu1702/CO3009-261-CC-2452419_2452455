#ifndef SOFTWARE_TIMER_H
#define SOFTWARE_TIMER_H

#include <stdint.h>

#define SOFTWARE_TIMER_COUNT 4U

/* IDs: 0..3. Expiry flags stay set until set, cancel, or init. */
extern uint8_t timer_flag[SOFTWARE_TIMER_COUNT];

/* Main/scheduler context only for all APIs and flag reads; never ISR. */
void software_timer_init(void);

/* Register once: delay=1, period=1, scheduler tick=10 ms. */
void software_timer_run(void);

/* Duration: ms, rounded up to 10 ms ticks without overflow.
 * Zero expires now; setting restarts the timer. Invalid IDs are ignored.
 * Expiry depends on update-task phase/latency. */
void setTimer(uint8_t id, uint32_t duration_ms);

/* Stop and clear the flag; ignore invalid IDs. */
void cancelTimer(uint8_t id);

#endif
