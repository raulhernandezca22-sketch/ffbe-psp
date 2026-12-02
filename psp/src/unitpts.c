#include "unitpts.h"
#include "unitup.h"

#include <stdlib.h>
#include <string.h>

typedef struct __attribute__((packed)) { uint16_t pot[6], door[6]; } PtCap;            /* 24 B */
typedef struct __attribute__((packed)) { uint32_t id; uint16_t cap, pad; } PtUnit;      /* 8 B */
typedef struct __attribute__((packed)) { uint32_t id; uint8_t role, pad[3]; uint32_t lb; uint16_t val[6]; } PtMat;   /* 24 B */
typedef struct __attribute__((packed)) { uint32_t id, series; uint8_t type, pad[3]; uint32_t value; } PtAward;    /* 16 B */

static PtCap *g_caps;
static PtUnit *g_units;
static PtMat *g_mats;
static PtAward *g_awards;
static uint32_t g_ncap, g_nunit, g_nmat, g_naward;

/* estado del jugador: bancos por serie (0 = común) y lo puesto en cada unidad */
#define BANKS 96
#define HELD 1024
typedef struct { uint32_t series, pts[PT_COUNT]; } Bank;   /* 60 B */
typedef struct { uint32_t id; uint16_t pot[6], door[6]; } Held;   /* 28 B */
static Bank g_banks[BANKS];
static int g_nbanks;
static Held g_held[HELD];
static int g_nheld;
static const uint16_t ZERO6[6];

int unitpts_step(int stat) { return stat == 0 ? 100 : stat == 1 ? 20 : 10; }

int unitpts_load(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    char m[4];
    uint32_t h[4];
    int ok = fread(m, 4, 1, f) == 1 && !memcmp(m, "FUP1", 4) && fread(h, 4, 4, f) == 4;
    if (ok) {
        g_caps = malloc(sizeof(PtCap) * (h[0] + 1));
        g_units = malloc(sizeof(PtUnit) * (h[1] + 1));
        g_mats = malloc(sizeof(PtMat) * (h[2] + 1));
        g_awards = malloc(sizeof(PtAward) * (h[3] + 1));
        ok = g_caps && g_units && g_mats && g_awards && fread(g_caps, sizeof(PtCap), h[0], f) == h[0] &&
             fread(g_units, sizeof(PtUnit), h[1], f) == h[1] && fread(g_mats, sizeof(PtMat), h[2], f) == h[2] &&
             fread(g_awards, sizeof(PtAward), h[3], f) == h[3];
        if (ok) { g_ncap = h[0]; g_nunit = h[1]; g_nmat = h[2]; g_naward = h[3]; }
    }
    fclose(f);
    return ok;
}

static const PtCap *cap_of(uint32_t id) {
    uint32_t lo = 0, hi = g_nunit;
    while (lo < hi) {
        uint32_t mid = (lo + hi) / 2;
        if (g_units[mid].id == id) return g_units[mid].cap < g_ncap ? &g_caps[g_units[mid].cap] : NULL;
        if (g_units[mid].id < id) lo = mid + 1; else hi = mid;
    }
    return NULL;
}

static const PtMat *mat_of(uint32_t id) {
    uint32_t lo = 0, hi = g_nmat;
    while (lo < hi) {
        uint32_t mid = (lo + hi) / 2;
        if (g_mats[mid].id == id) return &g_mats[mid];
        if (g_mats[mid].id < id) lo = mid + 1; else hi = mid;
    }
    return NULL;
}

static const PtAward *award_of(uint32_t id) {
    uint32_t lo = 0, hi = g_naward;
    while (lo < hi) {
        uint32_t mid = (lo + hi) / 2;
        if (g_awards[mid].id == id) return &g_awards[mid];
        if (g_awards[mid].id < id) lo = mid + 1; else hi = mid;
    }
    return NULL;
}

int unitpts_caps(uint32_t id, uint16_t *pot6, uint16_t *door6) {
    const PtCap *c = cap_of(id);
    if (pot6) { if (c) memcpy(pot6, c->pot, 12); else memset(pot6, 0, 12); }
    if (door6) { if (c) memcpy(door6, c->door, 12); else memset(door6, 0, 12); }
    return c != NULL;
}

static Held *held(uint32_t id, int create) {
    for (int i = 0; i < g_nheld; i++) if (g_held[i].id == id) return &g_held[i];
    if (!create || !id || g_nheld >= HELD) return NULL;
    memset(&g_held[g_nheld], 0, sizeof(Held));
    g_held[g_nheld].id = id;
    return &g_held[g_nheld++];
}

const uint16_t *unitpts_pots(uint32_t id) { Held *h = held(id, 0); return h ? h->pot : ZERO6; }
const uint16_t *unitpts_doors(uint32_t id) { Held *h = held(id, 0); return h ? h->door : ZERO6; }

void unitpts_stats(uint32_t id, uint32_t *add6) {
    Held *h = held(id, 0);
    if (h) for (int i = 0; i < 6; i++) add6[i] += h->pot[i];
}

static Bank *bank(uint32_t series, int create) {
    for (int i = 0; i < g_nbanks; i++) if (g_banks[i].series == series) return &g_banks[i];
    if (!create || g_nbanks >= BANKS) return NULL;
    memset(&g_banks[g_nbanks], 0, sizeof(Bank));
    g_banks[g_nbanks].series = series;
    return &g_banks[g_nbanks++];
}

uint32_t unitpts_bank(uint32_t series, int type) {
    Bank *b = type >= 0 && type < PT_COUNT ? bank(series, 0) : NULL;
    return b ? b->pts[type] : 0;
}

void unitpts_bank_add(uint32_t series, int type, uint32_t amount) {
    if (type < 0 || type >= PT_COUNT || !amount) return;
    Bank *b = bank(series, 1);
    if (b) b->pts[type] = b->pts[type] + amount < b->pts[type] ? 0xFFFFFFFFu : b->pts[type] + amount;
}

uint32_t unitpts_series(uint32_t id) {
    const UnitUp *u = unitup_unit(id);
    return u ? u->series : 0;
}

uint32_t unitpts_avail(uint32_t id, int type) {
    uint32_t s = unitpts_series(id), n = unitpts_bank(0, type);
    if (type != PT_EXP && s) n += unitpts_bank(s, type);   /* «series bank has no unit EXP» */
    return n;
}

uint32_t unitpts_room(uint32_t id, int type) {
    const PtCap *c = cap_of(id);
    if (!c) return 0;
    Held *h = held(id, 0);
    if (type >= PT_POT && type < PT_POT + 6) {
        int i = type - PT_POT;
        int have = h ? h->pot[i] : 0, top = c->pot[i] + (h ? h->door[i] : 0);
        return top > have ? (uint32_t)(top - have) : 0;
    }
    if (type >= PT_DOOR && type < PT_DOOR + 6) {
        int i = type - PT_DOOR, have = h ? h->door[i] : 0;
        return c->door[i] > have ? (uint32_t)(c->door[i] - have) : 0;
    }
    return 0;
}

int unitpts_spend(uint32_t id, int type, uint32_t amount) {
    if (!amount || amount > unitpts_avail(id, type)) return 0;
    if (type >= PT_POT && amount > unitpts_room(id, type)) return 0;   /* «stat enhancement exceeds unit cap» */
    uint32_t s = unitpts_series(id);
    Bank *sb = type != PT_EXP && s ? bank(s, 0) : NULL, *cb = bank(0, 0);
    uint32_t left = amount;
    if (sb) { uint32_t t = sb->pts[type] < left ? sb->pts[type] : left; sb->pts[type] -= t; left -= t; }
    if (left && cb) { uint32_t t = cb->pts[type] < left ? cb->pts[type] : left; cb->pts[type] -= t; left -= t; }
    if (type >= PT_POT) {
        Held *h = held(id, 1);
        if (!h) return 0;
        if (type < PT_DOOR) h->pot[type - PT_POT] = (uint16_t)(h->pot[type - PT_POT] + amount);
        else h->door[type - PT_DOOR] = (uint16_t)(h->door[type - PT_DOOR] + amount);
    }
    return 1;
}

int unitpts_material(uint32_t id) {
    const PtMat *m = mat_of(id);
    return m ? m->role : 0;
}

void unitpts_material_points(uint32_t id, uint32_t exp9, uint32_t *out14) {
    memset(out14, 0, sizeof(uint32_t) * PT_COUNT);
    const PtMat *m = mat_of(id);
    if (!m) return;
    if (m->role == 9) { out14[PT_EXP] = exp9; return; }
    int start = m->role == 13 ? PT_DOOR : PT_POT;
    for (int i = 0; i < 6; i++) out14[start + i] = m->val[i];
    if (m->role == 12) out14[PT_LB] = m->lb;
}

void unitpts_convert(uint32_t id, uint32_t exp9) {
    uint32_t p[PT_COUNT];
    unitpts_material_points(id, exp9, p);
    for (int t = 0; t < PT_COUNT; t++) unitpts_bank_add(0, t, p[t]);
}

int unitpts_award_info(uint32_t award_id, uint32_t *series, int *type, uint32_t *value) {
    const PtAward *a = award_of(award_id);
    if (!a || a->type >= PT_COUNT) return 0;
    if (series) *series = a->series;
    if (type) *type = a->type;
    if (value) *value = a->value;
    return 1;
}

int unitpts_award(uint32_t award_id, uint32_t count) {
    const PtAward *a = award_of(award_id);
    if (!a || a->type >= PT_COUNT) return 0;
    unitpts_bank_add(a->series, a->type, a->value * count);
    return 1;
}

const char *unitpts_type_name(int type) {
    static const char *N[PT_COUNT] = {"EXP", "LB", "HP", "MP", "ATK", "DEF", "MAG", "SPR",
                                      "Max HP", "Max MP", "Max ATK", "Max DEF", "Max MAG", "Max SPR"};
    return type >= 0 && type < PT_COUNT ? N[type] : "?";
}

void unitpts_move(uint32_t from, uint32_t to) {
    Held *h = held(from, 0);
    if (!h || from == to) return;
    Held *t = held(to, 0);
    if (t) {   /* ya había otra copia con lo suyo: se queda la que tenga más */
        int a = 0, b = 0;
        for (int i = 0; i < 6; i++) { a += h->pot[i] + h->door[i]; b += t->pot[i] + t->door[i]; }
        if (a > b) { memcpy(t->pot, h->pot, 12); memcpy(t->door, h->door, 12); }
        unitpts_clear(from);
        return;
    }
    h->id = to;
}

void unitpts_clear(uint32_t id) {
    for (int i = 0; i < g_nheld; i++)
        if (g_held[i].id == id) { g_held[i] = g_held[--g_nheld]; return; }
}

void unitpts_write(FILE *f) {
    uint32_t n = (uint32_t)g_nbanks;
    fwrite("UPT1", 4, 1, f);
    fwrite(&n, 4, 1, f);
    fwrite(g_banks, sizeof(Bank), n, f);
    n = (uint32_t)g_nheld;
    fwrite(&n, 4, 1, f);
    fwrite(g_held, sizeof(Held), n, f);
}

int unitpts_read(FILE *f) {
    char tag[4];
    uint32_t n = 0;
    g_nbanks = g_nheld = 0;
    if (fread(tag, 1, 4, f) != 4 || memcmp(tag, "UPT1", 4) || fread(&n, 4, 1, f) != 1 || n > BANKS ||
        fread(g_banks, sizeof(Bank), n, f) != n)
        return 0;
    g_nbanks = (int)n;
    if (fread(&n, 4, 1, f) != 1 || n > HELD || fread(g_held, sizeof(Held), n, f) != n) { g_nheld = 0; return 1; }
    g_nheld = (int)n;
    return 1;
}
