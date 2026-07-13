#ifndef TYPES_H
#define TYPES_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    LIGHT_RED = 0,
    LIGHT_YELLOW,
    LIGHT_GREEN,
    LIGHT_YELLOW_BLINK, /* mode nuit / défaut */
    LIGHT_OFF
} LightColor;

typedef enum {
    TL_PHASE_NS_GREEN = 0,
    TL_PHASE_NS_YELLOW,
    TL_PHASE_EW_GREEN,
    TL_PHASE_EW_YELLOW,
    TL_PHASE_PED,
    TL_PHASE_NIGHT,
    TL_PHASE_EMERGENCY,
    TL_PHASE_FAULT
} TrafficPhase;

typedef enum {
    ALERT_NONE = 0,
    ALERT_BEEP,
    ALERT_NOTIFY,
    ALERT_ALARM
} AlertLevel;

typedef struct {
    uint8_t queue_ns;       /* véhicules file N-S */
    uint8_t queue_ew;       /* véhicules file E-O */
    bool ped_request;       /* bouton piéton */
    bool emergency_ns;      /* véhicule prioritaire N-S */
    bool lamp_fault;        /* ampoule HS */
    bool night_mode;
    uint32_t timestamp_ms;
} SensorSample;

typedef struct {
    TrafficPhase phase;
    LightColor light_ns;
    LightColor light_ew;
    bool ped_walk;          /* piéton peut traverser */
    AlertLevel alert;
    uint8_t efficiency_score; /* 0..100 */
    uint16_t cycle_count;
    uint32_t phase_ms;      /* durée phase courante */
} TrafficStatus;

#endif
