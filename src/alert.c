#include "alert.h"
#include "traffic.h"
#include <stdio.h>

static AlertLevel g_last = ALERT_NONE;
static uint32_t g_last_ms = 0;
static TrafficPhase g_last_phase = TL_PHASE_NS_GREEN;

void alert_init(void) {
    g_last = ALERT_NONE;
    g_last_ms = 0;
    g_last_phase = TL_PHASE_NS_GREEN;
}

const char *alert_level_name(AlertLevel level) {
    switch (level) {
    case ALERT_NONE: return "NONE";
    case ALERT_BEEP: return "BEEP";
    case ALERT_NOTIFY: return "NOTIFY";
    case ALERT_ALARM: return "ALARM";
    default: return "?";
    }
}

void alert_process(const TrafficStatus *st, const SensorSample *s, uint32_t now_ms) {
    if (st->phase != g_last_phase) {
        printf("  -> Phase %s | NS=%s EW=%s%s\n",
               phase_name(st->phase),
               light_name(st->light_ns),
               light_name(st->light_ew),
               st->ped_walk ? " | PIETON VERT" : "");
        g_last_phase = st->phase;
    }

    if (st->alert == ALERT_NONE) {
        g_last = ALERT_NONE;
        return;
    }
    if (st->alert == g_last && (now_ms - g_last_ms) < 2200) return;
    g_last = st->alert;
    g_last_ms = now_ms;

    switch (st->alert) {
    case ALERT_BEEP:
        printf("  !! BEEP — changement de phase / file=%u|%u\n",
               s->queue_ns, s->queue_ew);
        break;
    case ALERT_NOTIFY:
        if (st->phase == TL_PHASE_PED)
            printf("  !! NOTIF — traversee pietonne active\n");
        else
            printf("  !! NOTIF — congestion (NS=%u EW=%u) score=%u\n",
                   s->queue_ns, s->queue_ew, st->efficiency_score);
        break;
    case ALERT_ALARM:
        if (st->phase == TL_PHASE_FAULT)
            printf("  !!! ALARME — panne ampoule — mode clignotant\n");
        else if (st->phase == TL_PHASE_EMERGENCY)
            printf("  !!! ALARME — priorite urgence N-S (feu vert force)\n");
        else
            printf("  !!! ALARME — defaut carrefour\n");
        break;
    default:
        break;
    }
}
