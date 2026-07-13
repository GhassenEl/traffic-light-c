#include "sensors.h"
#include "traffic.h"
#include "alert.h"
#include "config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
static void sleep_ms(unsigned ms) { Sleep(ms); }
#else
#include <unistd.h>
static void sleep_ms(unsigned ms) { usleep(ms * 1000); }
#endif

static void banner(void) {
    printf("====================================================\n");
    printf("  TrafficLight-C — Feu de circulation embarque\n");
    printf("  Phases / pietons / urgence / nuit / panne\n");
    printf("====================================================\n");
}

static void help(const char *exe) {
    printf("Usage:\n");
    printf("  %s sim [normal|congested|ped|emergency|night|fault] [seconds]\n", exe);
    printf("  %s demo\n", exe);
    printf("  %s help\n", exe);
}

static SimScenario parse_sc(const char *s) {
    if (!s) return SCENARIO_NORMAL;
    if (!strcmp(s, "congested")) return SCENARIO_CONGESTED;
    if (!strcmp(s, "ped")) return SCENARIO_PEDESTRIAN;
    if (!strcmp(s, "emergency")) return SCENARIO_EMERGENCY;
    if (!strcmp(s, "night")) return SCENARIO_NIGHT;
    if (!strcmp(s, "fault")) return SCENARIO_FAULT;
    return SCENARIO_NORMAL;
}

static void run_sim(SimScenario sc, int seconds) {
    uint32_t now = 0;
    int ticks = (seconds * 1000) / TICK_MS;
    int log_every = 1000 / TICK_MS;

    sensors_init(sc);
    traffic_init();
    alert_init();

    printf("\n[SIM] Scenario=%s duree=%ds\n", scenario_name(sc), seconds);
    printf("----+--------+-----+-----+------+------+------+----------\n");
    printf(" t  | Phase  | NS  | EW  | Qns  | Qew  |Score | PED\n");
    printf("----+--------+-----+-----+------+------+------+----------\n");

    for (int i = 0; i < ticks; i++) {
        SensorSample s = sensors_read(now);
        TrafficStatus st = traffic_update(&s);
        alert_process(&st, &s, now);

        if (i % log_every == 0) {
            printf("%3us | %-8s| %-3s | %-3s | %4u | %4u | %4u | %s\n",
                   now / 1000,
                   phase_name(st.phase),
                   light_name(st.light_ns),
                   light_name(st.light_ew),
                   s.queue_ns,
                   s.queue_ew,
                   st.efficiency_score,
                   st.ped_walk ? "WALK" : "-");
        }
        now += TICK_MS;
        if (seconds <= 6) sleep_ms(3);
    }
    printf("----+--------+-----+-----+------+------+------+----------\n");
    printf("[SIM] Termine. Cycles complets geres par le controleur.\n");
}

static void run_demo(void) {
    printf("\n=== DEMO: NORMAL -> PED -> EMERGENCY -> FAULT ===\n");
    run_sim(SCENARIO_NORMAL, 16);
    run_sim(SCENARIO_PEDESTRIAN, 14);
    run_sim(SCENARIO_EMERGENCY, 12);
    run_sim(SCENARIO_FAULT, 10);
}

int main(int argc, char **argv) {
    srand((unsigned)time(NULL));
    banner();

    if (argc < 2 || !strcmp(argv[1], "help") || !strcmp(argv[1], "-h")) {
        help(argv[0]);
        return 0;
    }
    if (!strcmp(argv[1], "demo")) {
        run_demo();
        return 0;
    }
    if (!strcmp(argv[1], "sim")) {
        SimScenario sc = parse_sc(argc >= 3 ? argv[2] : "normal");
        int seconds = argc >= 4 ? atoi(argv[3]) : 16;
        if (seconds < 3) seconds = 3;
        if (seconds > 180) seconds = 180;
        run_sim(sc, seconds);
        return 0;
    }
    help(argv[0]);
    return 1;
}
