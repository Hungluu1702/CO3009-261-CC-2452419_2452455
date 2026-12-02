#ifndef TRAFFIC_LIGHT_H
#define TRAFFIC_LIGHT_H

typedef enum {
  ROAD_1 = 1,
  ROAD_2 = 2
} TrafficRoad;

typedef enum {
  TRAFFIC_OFF,
  TRAFFIC_RED,
  TRAFFIC_GREEN,
  TRAFFIC_AMBER
} TrafficColor;

/* After peripheral init/remaps: release JTAG, keep SWD,
 * configure four outputs and set both roads RED. */
void traffic_init(void);

/* Main/scheduler only. Set one road; leave other GPIOs unchanged.
 * Ignore invalid road/color. FSM handles timing and cross-road safety:
 * set the outgoing road RED before the other turns GREEN. */
void traffic_set(TrafficRoad road, TrafficColor color);

/* After init, main/scheduler only. Set both roads in one GPIO write.
 * Valid: RED/RED, RED/GREEN, RED/AMBER, GREEN/RED, AMBER/RED.
 * Return 1 on success; invalid pairs set both RED and return 0. */
int traffic_set_pair(TrafficColor road_1, TrafficColor road_2);

#endif
