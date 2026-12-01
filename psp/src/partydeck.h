/* Grupos (Party 1..10), líder con su Leader Skill y los grupos guardados (Load / Save) del original.
 *
 * Núcleo compartido (PSP y Switch): solo C estándar más roster / items / espers / expedition.
 * Reglas (libgame.so y el servidor de exvius-offline):
 *  - MAX_PARTY_DECK_CNT = 10 grupos («Party 1».. «Party 10», UserPartyDeck); el que se usa es el activo;
 *  - cada grupo tiene su líder (member_type 1); su Leader Skill (UnitMst Uv6Rj1b0 → F_LEADER_SKILL_MST) sube las
 *    estadísticas de las unidades del grupo que son de las categorías que pide (BattleUtils::checkLeaderSkillCategory);
 *  - PARTY_SLOT_LIST_COUNT = 30 huecos para guardar un grupo con su equipo, su materia y su esper
 *    (PartyRegisterListSaveScene / ...LoadScene; servidor: party_save / party_load). Al cargar solo se pone lo que
 *    todavía se tiene: lo que lleva otra unidad que no está en el grupo se le quita a ella; si falta algo, avisa
 *    (PARTY_REGISTER_SLOT_CONFIRM_LOAD_DIFF_CAUTION); las unidades en una expedición no se cargan.
 * Forzado por la PSP: el grupo es de 6 (sin compañero) y el esper es uno para todo el grupo, como en el resto del
 * juego; las Vision Cards no se guardan en los huecos. */
#ifndef PARTYDECK_H
#define PARTYDECK_H

#include <stdint.h>
#include <stdio.h>

#define DECKS 10
#define DECK_UNITS 6
#define REG_SLOTS 30

typedef struct { uint32_t ids[DECK_UNITS]; int32_t esper; uint8_t leader, pad[3]; } Deck;   /* 32 B */
typedef struct {
    uint8_t used, leader, pad[2];
    uint32_t ids[DECK_UNITS];
    uint32_t equip[DECK_UNITS][6];
    uint32_t materia[DECK_UNITS][4];
    int32_t esper;
    uint32_t pad2;
} RegSlot;   /* 280 B */

extern int g_deck_active;   /* 0..9 */
extern int g_party_leader;  /* puesto (0..5) del líder del grupo en uso */

/* El grupo en uso (g_party_ids, g_esper_equipped, g_party_leader) pasa a su Deck / sale de otro. */
void deck_sync(void);
void deck_select(int deck);
const Deck *deck_at(int deck);
int deck_leader_slot(void);          /* el líder, o el primer puesto ocupado si el suyo está vacío */
void deck_set_leader(int slot);
int deck_uses(uint32_t unit);        /* la unidad está en alguno de los 10 grupos */
void deck_replace(uint32_t from, uint32_t to);   /* tras despertar: cambia de id en los 10 grupos */

/* Huecos de Load / Save */
const RegSlot *regslot_at(int slot);
int regslot_save(int slot);          /* 0 si el grupo está vacío (PARTY_REGISTER_SLOT_LIST_SAVE_NG_EMPTY) */
/* 0: ninguna unidad se pudo cargar; 1: cargado; *diff = 1 si falta alguna unidad o pieza */
int regslot_load(int slot, int *diff);

/* save.dat: 'DCK1' (grupos) y 'PRG1' (huecos) */
void deck_write(FILE *f);
int deck_read(FILE *f);              /* 0 si el bloque no está: todos los grupos empiezan con el de ahora */
void deck_init_from_party(void);

/* ---- Leader Skills (leader.dat, tools/build_leader.py) */
int leader_load(const char *path);
const char *leader_name(uint32_t unit);        /* NULL: la unidad no tiene LS (o leader.dat no está) */
const char *leader_desc(uint32_t unit);
/* % de ATK DEF MAG SPR HP MP que la LS de `leader` le da a `unit`; 0 si no le toca. */
int leader_bonus(uint32_t leader, uint32_t unit, int morale, int pct[6]);
/* La LS del líder del grupo en uso para esa unidad (si está en el grupo) */
int leader_party_bonus(uint32_t unit, int morale, int pct[6]);

#endif
