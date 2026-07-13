#ifndef TRAFFIC_H
#define TRAFFIC_H

#include "types.h"

void traffic_init(void);
void traffic_reset(void);
TrafficStatus traffic_update(const SensorSample *s);
const char *phase_name(TrafficPhase p);
const char *light_name(LightColor c);

#endif
