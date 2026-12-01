/* Grupos, líder / Leader Skill y huecos de Load / Save: ver partydeck.h.  Núcleo compartido. */
#include "partydeck.h"
#include "roster.h"
#include "items.h"
#include "espers.h"
#include "modes.h"
#include "expedition.h"
#include <stdlib.h>
#include <string.h>

int g_deck_active;
int g_party_leader;
static Deck g_decks[DECKS];
static RegSlot g_reg[REG_SLOTS];
static int g_deck_init;   /* partida nueva o de antes de los grupos: se arman con el grupo de ahora */

static int32_t esper_id_of(int index) { return index >= 0 && index < espers_count() ? (int32_t)esper_at(index)->id : -1; }
static int esper_index_of(int32_t id) {
    for (int i = 0; i < espers_count(); i++)
        if ((int32_t)esper_at(i)->id == id && esper_obtained(i)) return i;
    return -1;
}

void deck_sync(void) {
    if (!g_deck_init) deck_init_from_party();
    if (g_party_kind) return;   /* los grupos aparte (Dark Visions, Clash) no usan los 10 grupos */
    Deck *d = &g_decks[g_deck_active];
    memcpy(d->ids, g_party_ids, sizeof(d->ids));
    d->esper = esper_id_of(g_esper_equipped);
    d->leader = (uint8_t)(g_party_leader >= 0 && g_party_leader < DECK_UNITS ? g_party_leader : 0);
}

void deck_select(int deck) {
    if (deck < 0 || deck >= DECKS || g_party_kind) return;
    deck_sync();
    g_deck_active = deck;
    Deck *d = &g_decks[deck];
    int any = 0;
    for (int i = 0; i < DECK_UNITS; i++) {   /* una unidad que ya no se tiene (vendida, despertada) sale del grupo */
        if (d->ids[i] && !roster_owned(d->ids[i])) d->ids[i] = 0;
        any |= d->ids[i] != 0;
    }
    if (!any) memcpy(d->ids, g_party_ids, sizeof(d->ids));   /* el grupo no puede quedar vacío */
    memcpy(g_party_ids, d->ids, sizeof(d->ids));
    g_esper_equipped = esper_index_of(d->esper);
    g_party_leader = d->leader;
}

const Deck *deck_at(int deck) {
    if (deck < 0 || deck >= DECKS) return NULL;
    if (deck == g_deck_active) deck_sync();
    return &g_decks[deck];
}

int deck_leader_slot(void) {
    if (g_party_leader >= 0 && g_party_leader < DECK_UNITS && g_party_ids[g_party_leader]) return g_party_leader;
    for (int i = 0; i < DECK_UNITS; i++) if (g_party_ids[i]) return i;
    return 0;
}

void deck_set_leader(int slot) {
    if (slot >= 0 && slot < DECK_UNITS && g_party_ids[slot]) g_party_leader = slot;
}

int deck_uses(uint32_t unit) {
    if (!unit || !g_deck_init) return 0;
    for (int k = 0; k < DECKS; k++) {
        if (k == g_deck_active && !g_party_kind) continue;   /* el activo es g_party_ids (puede ir por delante) */
        for (int i = 0; i < DECK_UNITS; i++) if (g_decks[k].ids[i] == unit) return 1;
    }
    return 0;
}

void deck_replace(uint32_t from, uint32_t to) {
    for (int k = 0; k < DECKS; k++)
        for (int i = 0; i < DECK_UNITS; i++) if (g_decks[k].ids[i] == from) g_decks[k].ids[i] = to;
}

void deck_init_from_party(void) {
    for (int k = 0; k < DECKS; k++) {   /* como el repo: los 10 grupos empiezan con las mismas unidades */
        memcpy(g_decks[k].ids, party_main_ids(), sizeof(g_decks[k].ids));
        g_decks[k].esper = esper_id_of(party_main_esper());
        g_decks[k].leader = 0;
    }
    g_deck_active = 0;
    g_party_leader = 0;
    g_deck_init = 1;
}

/* ---- Load / Save ---- */
const RegSlot *regslot_at(int slot) { return slot >= 0 && slot < REG_SLOTS ? &g_reg[slot] : NULL; }

int regslot_save(int slot) {
    if (slot < 0 || slot >= REG_SLOTS || g_party_kind) return 0;
    int any = 0;
    for (int i = 0; i < DECK_UNITS; i++) any |= g_party_ids[i] != 0;
    if (!any) return 0;
    RegSlot *r = &g_reg[slot];
    memset(r, 0, sizeof(*r));
    r->used = 1;
    r->leader = (uint8_t)deck_leader_slot();
    for (int i = 0; i < DECK_UNITS; i++) {
        uint32_t u = g_party_ids[i];
        r->ids[i] = u;
        if (!u) continue;
        memcpy(r->equip[i], unit_equipment(u), sizeof(r->equip[i]));
        memcpy(r->materia[i], unit_materia(u), sizeof(r->materia[i]));
    }
    r->esper = esper_id_of(g_esper_equipped);
    return 1;
}

static int in_list(const uint32_t *ids, uint32_t u) {
    for (int i = 0; i < DECK_UNITS; i++) if (u && ids[i] == u) return 1;
    return 0;
}

/* Una pieza que no queda en el inventario se le quita a otra unidad que no está en el grupo que se carga. */
static int free_equip(uint32_t item, const uint32_t *keep) {
    for (int k = 0; k < roster_own_count(); k++) {
        uint32_t u = roster_own_at(k);
        if (in_list(keep, u)) continue;
        uint32_t *eq = unit_equipment(u);
        for (int s = 0; s < 6; s++) if (eq[s] == item) { equip_set(u, s, 0); return 1; }
    }
    return 0;
}
static int free_materia(uint32_t m, const uint32_t *keep) {
    for (int k = 0; k < roster_own_count(); k++) {
        uint32_t u = roster_own_at(k);
        if (in_list(keep, u)) continue;
        uint32_t *ma = unit_materia(u);
        for (int s = 0; s < 4; s++) if (ma[s] == m) { materia_set(u, s, 0); return 1; }
    }
    return 0;
}

int regslot_load(int slot, int *diff) {
    if (diff) *diff = 0;
    if (slot < 0 || slot >= REG_SLOTS || g_party_kind || !g_reg[slot].used) return 0;
    const RegSlot *r = &g_reg[slot];
    uint32_t ids[DECK_UNITS];
    int any = 0, lost = 0;
    for (int i = 0; i < DECK_UNITS; i++) {
        ids[i] = r->ids[i] && roster_owned(r->ids[i]) && !expd_busy(r->ids[i]) ? r->ids[i] : 0;
        lost |= r->ids[i] && !ids[i];
        any |= ids[i] != 0;
    }
    if (!any) return 0;   /* PARTY_REGISTER_SLOT_CONFIRM_UNIT_NOTHING */
    memcpy(g_party_ids, ids, sizeof(ids));
    g_party_leader = r->leader;
    if (r->esper >= 0) {
        int e = esper_index_of(r->esper);
        if (e >= 0) g_esper_equipped = e; else lost = 1;
    } else g_esper_equipped = -1;
    /* 1: lo que cada unidad lleva y no va, al inventario (así se pueden pasar piezas entre ellas) */
    for (int i = 0; i < DECK_UNITS; i++) {
        uint32_t u = ids[i];
        if (!u) continue;
        uint32_t *eq = unit_equipment(u), *ma = unit_materia(u);
        for (int s = 0; s < 6; s++) if (eq[s] && eq[s] != r->equip[i][s]) equip_set(u, s, 0);
        for (int s = 0; s < 4; s++) if (ma[s] && ma[s] != r->materia[i][s]) materia_set(u, s, 0);
    }
    /* 2: ponerse lo guardado */
    for (int i = 0; i < DECK_UNITS; i++) {
        uint32_t u = ids[i];
        if (!u) continue;
        for (int s = 0; s < 6; s++) {
            uint32_t want = r->equip[i][s];
            if (!want || unit_equipment(u)[s] == want) continue;
            if (inv_count(want) <= 0) free_equip(want, ids);
            if (!equip_set(u, s, want)) lost = 1;
        }
        for (int s = 0; s < 4; s++) {
            uint32_t want = r->materia[i][s];
            if (!want || unit_materia(u)[s] == want) continue;
            if (inv_count(want) <= 0) free_materia(want, ids);
            if (!materia_set(u, s, want)) lost = 1;
        }
    }
    deck_sync();
    if (diff) *diff = lost;
    return 1;
}

void deck_write(FILE *f) {
    deck_sync();
    uint32_t n = DECKS, active = (uint32_t)g_deck_active, m = REG_SLOTS;
    fwrite("DCK1", 4, 1, f);
    fwrite(&n, 4, 1, f);
    fwrite(&active, 4, 1, f);
    fwrite(g_decks, sizeof(Deck), DECKS, f);
    fwrite("PRG1", 4, 1, f);
    fwrite(&m, 4, 1, f);
    fwrite(g_reg, sizeof(RegSlot), REG_SLOTS, f);
}

int deck_read(FILE *f) {
    char tag[4];
    uint32_t n = 0, active = 0;
    memset(g_reg, 0, sizeof(g_reg));
    if (fread(tag, 1, 4, f) != 4 || memcmp(tag, "DCK1", 4) || fread(&n, 4, 1, f) != 1 || n != DECKS ||
        fread(&active, 4, 1, f) != 1 || fread(g_decks, sizeof(Deck), DECKS, f) != DECKS) {
        deck_init_from_party();
        return 0;
    }
    g_deck_active = active < DECKS ? (int)active : 0;
    g_deck_init = 1;
    g_party_leader = g_decks[g_deck_active].leader;   /* g_party_ids ya viene de roster_read */
    if (fread(tag, 1, 4, f) == 4 && !memcmp(tag, "PRG1", 4) && fread(&n, 4, 1, f) == 1 && n == REG_SLOTS &&
        fread(g_reg, sizeof(RegSlot), REG_SLOTS, f) != REG_SLOTS)
        memset(g_reg, 0, sizeof(g_reg));
    return 1;
}

/* ---- Leader Skills ---- */
#define LS_PARTS 4
#define LS_IDS 8
typedef struct {
    uint8_t parts, plen[LS_PARTS], pad[3];
    uint32_t ids[LS_PARTS][LS_IDS];
    int32_t val[6], morale[6];
} LsGroup;   /* 184 B */
typedef struct {
    uint32_t id, ability;
    uint8_t kind, groups, pad[6];
    char name[40], desc[256];
    LsGroup g[2];
} LsRecord;  /* 680 B */
typedef struct { uint32_t unit, n, cats[8]; } LsCats;   /* 40 B (n en el primer byte) */

static uint32_t *g_ls_units;     /* pares (unidad, índice) */
static LsRecord *g_ls;
static LsCats *g_ls_cats;
static uint32_t g_ls_nu, g_ls_n, g_ls_nc;

int leader_load(const char *path) {
    FILE *f = fopen(path, "rb");
    char m[4];
    uint32_t h[5];
    if (!f) return 0;
    if (fread(m, 1, 4, f) != 4 || memcmp(m, "FLS1", 4) || fread(h, 4, 5, f) != 5 || h[0] > 100000 || h[1] > 10000 ||
        h[2] > 100000) { fclose(f); return 0; }
    g_ls_units = malloc(h[0] * 8 + 8);
    g_ls = malloc(h[1] * sizeof(LsRecord) + 8);
    g_ls_cats = malloc(h[2] * sizeof(LsCats) + 8);
    if (g_ls_units && g_ls && g_ls_cats && fread(g_ls_units, 8, h[0], f) == h[0] &&
        fread(g_ls, sizeof(LsRecord), h[1], f) == h[1] && fread(g_ls_cats, sizeof(LsCats), h[2], f) == h[2]) {
        g_ls_nu = h[0]; g_ls_n = h[1]; g_ls_nc = h[2];
    }
    fclose(f);
    return (int)g_ls_n;
}

static const LsRecord *ls_of(uint32_t unit) {
    int lo = 0, hi = (int)g_ls_nu - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (g_ls_units[mid * 2] == unit) return g_ls_units[mid * 2 + 1] < g_ls_n ? &g_ls[g_ls_units[mid * 2 + 1]] : NULL;
        if (g_ls_units[mid * 2] < unit) lo = mid + 1; else hi = mid - 1;
    }
    return NULL;
}

static const LsCats *cats_of(uint32_t unit) {
    int lo = 0, hi = (int)g_ls_nc - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (g_ls_cats[mid].unit == unit) return &g_ls_cats[mid];
        if (g_ls_cats[mid].unit < unit) lo = mid + 1; else hi = mid - 1;
    }
    return NULL;
}

const char *leader_name(uint32_t unit) { const LsRecord *r = ls_of(unit); return r ? r->name : NULL; }
const char *leader_desc(uint32_t unit) { const LsRecord *r = ls_of(unit); return r ? r->desc : NULL; }

/* '@' grupos (el primero que cumple es el que vale), '&' partes (todas), ':' categorías (basta una) */
int leader_bonus(uint32_t leader, uint32_t unit, int morale, int pct[6]) {
    const LsRecord *r = ls_of(leader);
    const LsCats *c = cats_of(unit);
    if (!r || !c) return 0;
    int nc = (int)(c->n & 0xff);
    for (int g = 0; g < r->groups && g < 2; g++) {
        const LsGroup *gr = &r->g[g];
        int ok = gr->parts > 0;
        for (int p = 0; p < gr->parts && p < LS_PARTS && ok; p++) {
            int hit = 0;
            for (int k = 0; k < gr->plen[p] && k < LS_IDS && !hit; k++)
                for (int j = 0; j < nc && j < 8; j++) hit |= c->cats[j] == gr->ids[p][k];
            ok = hit;
        }
        if (!ok) continue;
        for (int i = 0; i < 6; i++) pct[i] = morale && r->kind == 2 ? gr->morale[i] : gr->val[i];
        return 1;
    }
    return 0;
}

int leader_party_bonus(uint32_t unit, int morale, int pct[6]) {
    int in = 0;
    for (int i = 0; i < DECK_UNITS; i++) in |= unit && g_party_ids[i] == unit;
    if (!in) return 0;
    return leader_bonus(g_party_ids[deck_leader_slot()], unit, morale, pct);
}
