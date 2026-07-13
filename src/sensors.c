#include "sensors.h"
#include "config.h"
#include <stdlib.h>

static SimScenario g_sc = SCENARIO_NORMAL;
static uint32_t g_phase;
static uint8_t g_q_ns = 3;
static uint8_t g_q_ew = 2;

void sensors_init(SimScenario scenario) {
    g_sc = scenario;
    g_phase = 0;
    g_q_ns = 3;
    g_q_ew = 2;
}

void sensors_set_scenario(SimScenario scenario) {
    sensors_init(scenario);
}

const char *scenario_name(SimScenario s) {
    switch (s) {
    case SCENARIO_NORMAL: return "NORMAL";
    case SCENARIO_CONGESTED: return "CONGESTED";
    case SCENARIO_PEDESTRIAN: return "PEDESTRIAN";
    case SCENARIO_EMERGENCY: return "EMERGENCY";
    case SCENARIO_NIGHT: return "NIGHT";
    case SCENARIO_FAULT: return "FAULT";
    default: return "?";
    }
}

SensorSample sensors_read(uint32_t now_ms) {
    SensorSample s;
    g_phase++;

    s.timestamp_ms = now_ms;
    s.queue_ns = g_q_ns;
    s.queue_ew = g_q_ew;
    s.ped_request = false;
    s.emergency_ns = false;
    s.lamp_fault = false;
    s.night_mode = false;

    switch (g_sc) {
    case SCENARIO_NORMAL:
        if ((g_phase % 20) == 0 && g_q_ns < 12) g_q_ns++;
        if ((g_phase % 25) == 0 && g_q_ew < 10) g_q_ew++;
        if ((g_phase % 15) == 5 && g_q_ns > 0) g_q_ns--;
        if ((g_phase % 18) == 7 && g_q_ew > 0) g_q_ew--;
        break;
    case SCENARIO_CONGESTED:
        if (g_q_ns < 18) g_q_ns += (g_phase % 3 == 0) ? 1 : 0;
        if (g_q_ew < 16) g_q_ew += (g_phase % 4 == 0) ? 1 : 0;
        break;
    case SCENARIO_PEDESTRIAN:
        if (g_phase == 8 || g_phase == 45) s.ped_request = true;
        if ((g_phase % 12) == 0 && g_q_ns > 0) g_q_ns--;
        break;
    case SCENARIO_EMERGENCY:
        if (g_phase == 12) s.emergency_ns = true;
        if (g_phase > 12 && g_phase < 40) s.emergency_ns = true;
        g_q_ns = 6;
        g_q_ew = 5;
        break;
    case SCENARIO_NIGHT:
        s.night_mode = true;
        g_q_ns = (g_phase % 40 < 5) ? 1 : 0;
        g_q_ew = (g_phase % 50 < 4) ? 1 : 0;
        break;
    case SCENARIO_FAULT:
        if (g_phase > 20) s.lamp_fault = true;
        g_q_ns = 4;
        g_q_ew = 4;
        break;
    }

    s.queue_ns = g_q_ns;
    s.queue_ew = g_q_ew;
    return s;
}
