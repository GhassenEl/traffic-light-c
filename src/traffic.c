#include "traffic.h"
#include "config.h"
#include <string.h>

static TrafficPhase g_phase;
static uint32_t g_phase_start;
static uint16_t g_cycles;
static bool g_ped_latched;
static bool g_emergency_latched;

void traffic_init(void) {
    traffic_reset();
}

void traffic_reset(void) {
    g_phase = TL_PHASE_NS_GREEN;
    g_phase_start = 0;
    g_cycles = 0;
    g_ped_latched = false;
    g_emergency_latched = false;
}

const char *phase_name(TrafficPhase p) {
    switch (p) {
    case TL_PHASE_NS_GREEN: return "NS_GREEN";
    case TL_PHASE_NS_YELLOW: return "NS_YELLOW";
    case TL_PHASE_EW_GREEN: return "EW_GREEN";
    case TL_PHASE_EW_YELLOW: return "EW_YELLOW";
    case TL_PHASE_PED: return "PEDESTRIAN";
    case TL_PHASE_NIGHT: return "NIGHT";
    case TL_PHASE_EMERGENCY: return "EMERGENCY";
    case TL_PHASE_FAULT: return "FAULT";
    default: return "?";
    }
}

const char *light_name(LightColor c) {
    switch (c) {
    case LIGHT_RED: return "RED";
    case LIGHT_YELLOW: return "YEL";
    case LIGHT_GREEN: return "GRN";
    case LIGHT_YELLOW_BLINK: return "BLINK";
    case LIGHT_OFF: return "OFF";
    default: return "?";
    }
}

static uint32_t green_duration(const SensorSample *s, bool for_ns) {
    uint8_t q = for_ns ? s->queue_ns : s->queue_ew;
    uint32_t extra = (uint32_t)q * 200;
    uint32_t d = GREEN_MS + extra;
    if (d > GREEN_MS * 2) d = GREEN_MS * 2;
    if (d < MIN_GREEN_MS) d = MIN_GREEN_MS;
    return d;
}

static void set_lights(TrafficStatus *st) {
    st->ped_walk = false;
    switch (g_phase) {
    case TL_PHASE_NS_GREEN:
        st->light_ns = LIGHT_GREEN;
        st->light_ew = LIGHT_RED;
        break;
    case TL_PHASE_NS_YELLOW:
        st->light_ns = LIGHT_YELLOW;
        st->light_ew = LIGHT_RED;
        break;
    case TL_PHASE_EW_GREEN:
        st->light_ns = LIGHT_RED;
        st->light_ew = LIGHT_GREEN;
        break;
    case TL_PHASE_EW_YELLOW:
        st->light_ns = LIGHT_RED;
        st->light_ew = LIGHT_YELLOW;
        break;
    case TL_PHASE_PED:
        st->light_ns = LIGHT_RED;
        st->light_ew = LIGHT_RED;
        st->ped_walk = true;
        break;
    case TL_PHASE_NIGHT:
        st->light_ns = LIGHT_YELLOW_BLINK;
        st->light_ew = LIGHT_YELLOW_BLINK;
        break;
    case TL_PHASE_EMERGENCY:
        st->light_ns = LIGHT_GREEN;
        st->light_ew = LIGHT_RED;
        break;
    case TL_PHASE_FAULT:
        st->light_ns = LIGHT_YELLOW_BLINK;
        st->light_ew = LIGHT_YELLOW_BLINK;
        break;
    }
}

TrafficStatus traffic_update(const SensorSample *s) {
    TrafficStatus st;
    memset(&st, 0, sizeof(st));

    if (s->ped_request) g_ped_latched = true;
    if (s->emergency_ns) g_emergency_latched = true;

    uint32_t elapsed = s->timestamp_ms - g_phase_start;
    AlertLevel alert = ALERT_NONE;
    int score = 100;

    if (s->lamp_fault) {
        g_phase = TL_PHASE_FAULT;
        alert = ALERT_ALARM;
        score -= 50;
    } else if (s->night_mode && g_phase != TL_PHASE_EMERGENCY) {
        g_phase = TL_PHASE_NIGHT;
        if (s->queue_ns + s->queue_ew > 2 && alert < ALERT_BEEP)
            alert = ALERT_BEEP;
    } else if (g_emergency_latched && !s->lamp_fault) {
        if (g_phase != TL_PHASE_EMERGENCY) {
            g_phase = TL_PHASE_EMERGENCY;
            g_phase_start = s->timestamp_ms;
            alert = ALERT_ALARM;
        }
        elapsed = s->timestamp_ms - g_phase_start;
        if (!s->emergency_ns && elapsed > 3000) {
            g_emergency_latched = false;
            g_phase = TL_PHASE_NS_YELLOW;
            g_phase_start = s->timestamp_ms;
        }
    } else {
        /* Machine à états classique */
        uint32_t need = 0;
        switch (g_phase) {
        case TL_PHASE_NS_GREEN:
            need = green_duration(s, true);
            if (elapsed >= need) {
                g_phase = TL_PHASE_NS_YELLOW;
                g_phase_start = s->timestamp_ms;
                if (alert < ALERT_BEEP) alert = ALERT_BEEP;
            }
            break;
        case TL_PHASE_NS_YELLOW:
            if (elapsed >= YELLOW_MS) {
                if (g_ped_latched) {
                    g_phase = TL_PHASE_PED;
                    g_ped_latched = false;
                } else {
                    g_phase = TL_PHASE_EW_GREEN;
                }
                g_phase_start = s->timestamp_ms;
            }
            break;
        case TL_PHASE_EW_GREEN:
            need = green_duration(s, false);
            if (elapsed >= need) {
                g_phase = TL_PHASE_EW_YELLOW;
                g_phase_start = s->timestamp_ms;
                if (alert < ALERT_BEEP) alert = ALERT_BEEP;
            }
            break;
        case TL_PHASE_EW_YELLOW:
            if (elapsed >= YELLOW_MS) {
                g_phase = TL_PHASE_NS_GREEN;
                g_phase_start = s->timestamp_ms;
                g_cycles++;
            }
            break;
        case TL_PHASE_PED:
            if (elapsed >= PED_WALK_MS) {
                g_phase = TL_PHASE_EW_GREEN;
                g_phase_start = s->timestamp_ms;
                if (alert < ALERT_NOTIFY) alert = ALERT_NOTIFY;
            }
            break;
        case TL_PHASE_NIGHT:
        case TL_PHASE_EMERGENCY:
        case TL_PHASE_FAULT:
            break;
        }
    }

    if (s->queue_ns >= QUEUE_CRIT || s->queue_ew >= QUEUE_CRIT) {
        score -= 35;
        if (alert < ALERT_NOTIFY) alert = ALERT_NOTIFY;
    } else if (s->queue_ns >= QUEUE_WARN || s->queue_ew >= QUEUE_WARN) {
        score -= 15;
        if (alert < ALERT_BEEP) alert = ALERT_BEEP;
    }

    if (score < 0) score = 0;
    if (score > 100) score = 100;

    set_lights(&st);
    st.phase = g_phase;
    st.alert = alert;
    st.efficiency_score = (uint8_t)score;
    st.cycle_count = g_cycles;
    st.phase_ms = s->timestamp_ms - g_phase_start;
    return st;
}
