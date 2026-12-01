/* REPEAT de la pelea: ver battlerep.h.  Núcleo compartido: solo C estándar. */
#include "battlerep.h"
#include <string.h>

static RepUnit g_cur[REP_UNITS];    /* lo que se va haciendo en esta vuelta */
static RepUnit g_last[REP_UNITS];   /* lo que se repite */
static uint32_t g_frame;            /* cuadros desde que empezó la vuelta */
static uint32_t g_first;            /* cuadro de la primera acción de la vuelta */
static int g_any;                   /* ¿se hizo algo en esta vuelta? */
static int g_have;

static int g_run;                   /* repitiendo */
static uint32_t g_run_frame;        /* cuadros desde que se apretó REPEAT */
static int g_next[REP_UNITS];       /* siguiente acción de cada unidad */
static int g_skip[REP_UNITS];

void rep_turn_begin(void) {
    memset(g_cur, 0, sizeof(g_cur));
    g_frame = g_first = 0;
    g_any = 0;
    g_run = 0;
}

void rep_turn_end(void) {
    if (g_any) {   /* una vuelta sin nada (todos dormidos, por ejemplo) no borra lo de antes */
        for (int u = 0; u < REP_UNITS; u++)
            for (int i = 0; i < g_cur[u].n; i++) g_cur[u].a[i].frame -= g_first;
        memcpy(g_last, g_cur, sizeof(g_last));
        g_have = 1;
    }
    g_any = 0;
    g_run = 0;
}

void rep_tick(void) {
    g_frame++;
    if (g_run) g_run_frame++;
}

void rep_note(int unit, uint32_t unit_id, int kind, uint32_t id, int ally, int enemy) {
    if (unit < 0 || unit >= REP_UNITS || kind == REP_NONE) return;
    RepUnit *r = &g_cur[unit];
    if (r->unit_id != unit_id) { r->unit_id = unit_id; r->n = 0; }
    if (r->n >= REP_ACTS) return;
    if (!g_any) { g_any = 1; g_first = g_frame; }
    RepAct *a = &r->a[r->n++];
    a->kind = (uint8_t)kind;
    a->ally = (int8_t)ally;
    a->enemy = (int8_t)enemy;
    a->pad = 0;
    a->id = id;
    a->frame = g_frame;
}

void rep_forget(void) {
    memset(g_last, 0, sizeof(g_last));
    memset(g_cur, 0, sizeof(g_cur));
    g_have = g_run = g_any = 0;
}

int rep_have(void) { return g_have; }

const RepUnit *rep_last(int unit) { return unit >= 0 && unit < REP_UNITS && g_have ? &g_last[unit] : NULL; }

int rep_start(const uint32_t *unit_ids) {
    if (!g_have) return 0;
    int any = 0;
    for (int u = 0; u < REP_UNITS; u++) {
        g_next[u] = 0;
        g_skip[u] = !unit_ids || g_last[u].unit_id != unit_ids[u] || g_last[u].n == 0;
        any |= !g_skip[u];
    }
    g_run = any;
    g_run_frame = 0;
    return any;
}

int rep_running(void) { return g_run; }
void rep_stop(void) { g_run = 0; }

static void check_end(void) {
    for (int u = 0; u < REP_UNITS; u++)
        if (!g_skip[u] && g_next[u] < g_last[u].n) return;
    g_run = 0;
}

int rep_due(int unit, RepAct *out) {
    if (!g_run || unit < 0 || unit >= REP_UNITS || g_skip[unit] || g_next[unit] >= g_last[unit].n) return 0;
    const RepAct *a = &g_last[unit].a[g_next[unit]];
    if (a->frame > g_run_frame) return 0;
    if (out) *out = *a;
    return 1;
}

void rep_done(int unit) {
    if (unit < 0 || unit >= REP_UNITS) return;
    g_next[unit]++;
    check_end();
}

void rep_skip(int unit) {
    if (unit < 0 || unit >= REP_UNITS) return;
    g_skip[unit] = 1;
    check_end();
}
