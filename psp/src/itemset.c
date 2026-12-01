/* Item Set: ver itemset.h.  Núcleo compartido: solo C estándar e items.h. */
#include "itemset.h"
#include "items.h"
#include <stdlib.h>
#include <string.h>

static ItemSetSlot g_slots[ITEMSET_SLOTS];
static uint32_t *g_max;          /* pares (id, CarryMaxNum) ordenados por id */
static uint32_t g_max_count;

int itemset_load_max(const char *path) {
    FILE *f = fopen(path, "rb");
    char m[4];
    uint32_t n = 0;
    if (f && fread(m, 1, 4, f) == 4 && !memcmp(m, "FCRY", 4) && fread(&n, 4, 1, f) == 1 && n < 100000) {
        g_max = malloc(n * 8 + 8);
        if (g_max && fread(g_max, 8, n, f) == n) g_max_count = n;
    }
    if (f) fclose(f);
    return (int)g_max_count;
}

int itemset_carry_max(uint32_t id) {
    if (!id) return 0;
    if (!g_max_count) {   /* sin itemset.dat: 10 para lo que se usa en la pelea (el tope de la Potion) */
        const Consumable *c = items_consumable(id);
        return c && c->skill ? 10 : 0;
    }
    int lo = 0, hi = (int)g_max_count - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (g_max[mid * 2] == id) return (int)g_max[mid * 2 + 1];
        if (g_max[mid * 2] < id) lo = mid + 1; else hi = mid - 1;
    }
    return 0;
}

const ItemSetSlot *itemset_slot(int slot) {
    return slot >= 0 && slot < ITEMSET_SLOTS ? &g_slots[slot] : NULL;
}

int itemset_carried(uint32_t id) {
    int n = 0;
    for (int i = 0; i < ITEMSET_SLOTS; i++) if (id && g_slots[i].id == id) n += g_slots[i].count;
    return n;
}

int itemset_free(uint32_t id) {
    int n = inv_count(id) - itemset_carried(id);
    return n > 0 ? n : 0;
}

int itemset_slot_max(int slot, uint32_t id) {
    if (slot < 0 || slot >= ITEMSET_SLOTS) return 0;
    int n = itemset_free(id) + (g_slots[slot].id == id ? g_slots[slot].count : 0);
    int cap = itemset_carry_max(id);
    if (n > cap) n = cap;
    return n > ITEMSET_NUM_MAX ? ITEMSET_NUM_MAX : n;
}

void itemset_put(int slot, uint32_t id, int count) {
    if (slot < 0 || slot >= ITEMSET_SLOTS) return;
    int max = itemset_slot_max(slot, id);
    if (count > max) count = max;
    if (!id || count <= 0) { g_slots[slot].id = 0; g_slots[slot].count = 0; return; }
    g_slots[slot].id = id;
    g_slots[slot].count = count;
}

void itemset_reset(void) { memset(g_slots, 0, sizeof(g_slots)); }
void itemset_clear(void) { memset(g_slots, 0, sizeof(g_slots)); }

int itemset_restock(void) {
    int changed = 0;
    for (int i = 0; i < ITEMSET_SLOTS; i++) {
        ItemSetSlot *s = &g_slots[i];
        if (!s->id) continue;
        int need = itemset_carry_max(s->id) - s->count, have = itemset_free(s->id);
        int take = need < have ? need : have;
        if (take > 0) { s->count += take; changed = 1; }
    }
    return changed;
}

int itemset_active(void) {
    int n = 0;
    for (int i = 0; i < ITEMSET_SLOTS; i++) n += g_slots[i].id != 0;
    return n;
}

void itemset_sanitize(void) {
    for (int i = 0; i < ITEMSET_SLOTS; i++) {
        ItemSetSlot *s = &g_slots[i];
        if (!s->id) continue;
        int over = itemset_carried(s->id) - inv_count(s->id);
        if (over > 0) s->count = s->count > over ? s->count - over : 0;
        int cap = itemset_carry_max(s->id);
        if (s->count > cap) s->count = cap;
        if (!cap) { s->id = 0; s->count = 0; }
    }
}

int itemset_battle_count(uint32_t id) { return itemset_carried(id); }

int itemset_battle_use(uint32_t id) {
    for (int i = 0; i < ITEMSET_SLOTS; i++) {
        ItemSetSlot *s = &g_slots[i];
        if (s->id == id && s->count > 0) {
            s->count--;   /* el hueco se queda aunque llegue a 0, para «Restock» */
            inv_add(id, -1);
            return 1;
        }
    }
    return 0;
}

void itemset_write(FILE *f) {
    uint32_t n = ITEMSET_SLOTS;
    fwrite("IST1", 4, 1, f);
    fwrite(&n, 4, 1, f);
    for (int i = 0; i < ITEMSET_SLOTS; i++) {
        uint32_t c = (uint32_t)g_slots[i].count;
        fwrite(&g_slots[i].id, 4, 1, f);
        fwrite(&c, 4, 1, f);
    }
}

int itemset_read(FILE *f) {
    char m[4];
    uint32_t n = 0;
    itemset_clear();
    if (fread(m, 1, 4, f) != 4 || memcmp(m, "IST1", 4) || fread(&n, 4, 1, f) != 1 || n > 64) return 0;
    for (uint32_t i = 0; i < n; i++) {
        uint32_t id = 0, c = 0;
        if (fread(&id, 4, 1, f) != 1 || fread(&c, 4, 1, f) != 1) break;
        if (i < ITEMSET_SLOTS && id && c <= ITEMSET_NUM_MAX) { g_slots[i].id = id; g_slots[i].count = (int)c; }
    }
    return 1;
}

void itemset_autofill(void) {
    itemset_clear();
    int slot = 0;
    uint32_t last = 0;
    for (;;) {   /* por id, como la lista de objetos */
        uint32_t best = 0;
        for (int i = 0; i < inv_size(); i++) {
            uint32_t id = inv_id_at(i);
            if (id > last && (!best || id < best) && itemset_carry_max(id) > 0) best = id;
        }
        if (!best || slot >= ITEMSET_SLOTS) break;
        last = best;
        itemset_put(slot, best, itemset_carry_max(best));
        if (g_slots[slot].id) slot++;
    }
}
