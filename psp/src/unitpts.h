/* Puntos de mejora de las unidades (Enhancement Points de v0.1.93): Level Up con EXP, Stat Boost (pots), MAX STATS
 * y los premios de serie. Reglas de exvius_actions_shops.py del repo (convert_material_units, unit_use_point,
 * series_point_award); datos de unitpts.dat (FUP1, tools/build_unitpts.py). Sin cabeceras de la PSP: se comparte
 * con el port de Switch. */
#ifndef UNITPTS_H
#define UNITPTS_H
#include <stdint.h>
#include <stdio.h>

enum { PT_EXP = 0, PT_LB = 1, PT_POT = 2, PT_DOOR = 8, PT_COUNT = 14 };   /* PT_POT + estadística, PT_DOOR + estadística */

/* lo que suma cada toque en Stat Boost (UnitEnhanceStatusUpContents::ADD_STATUS_VALUE_ONCE_*: 100 HP, 20 MP, 10 el resto) */
int unitpts_step(int stat);

int unitpts_load(const char *path);

/* topes de la unidad: pots y MAX STATS de HP..SPR; 0 si no tiene */
int unitpts_caps(uint32_t id, uint16_t *pot6, uint16_t *door6);
/* lo que ya tiene puesto (punteros de 6, nunca NULL) */
const uint16_t *unitpts_pots(uint32_t id);
const uint16_t *unitpts_doors(uint32_t id);
/* lo que suma a HP..SPR (los pots; MAX STATS solo sube el tope) */
void unitpts_stats(uint32_t id, uint32_t *add6);

/* bancos: serie 0 = común */
uint32_t unitpts_bank(uint32_t series, int type);
void unitpts_bank_add(uint32_t series, int type, uint32_t amount);
uint32_t unitpts_series(uint32_t id);
/* lo que puede gastar la unidad: su serie + el común (la EXP solo del común) */
uint32_t unitpts_avail(uint32_t id, int type);

/* gasta en la unidad: EXP no se toca aquí (la sube quien llama). Devuelve 0 si no alcanza o pasa del tope.
 * Forzado por la PSP: se gasta primero el banco de la serie y luego el común (el original deja elegir). */
int unitpts_spend(uint32_t id, int type, uint32_t amount);
/* lo que aún cabe en la estadística (pots: tope + MAX STATS puestos − pots; MAX STATS: tope − puestos) */
uint32_t unitpts_room(uint32_t id, int type);

/* unidades material (useType 1): papel 9 EXP, 12 pots, 13 MAX STATS; 0 si no es material */
int unitpts_material(uint32_t id);
/* suma al banco común lo que da una copia (exp9 = la EXP de fusión para el papel 9) */
void unitpts_convert(uint32_t id, uint32_t exp9);
/* lo que daría una copia, sin sumarlo (puntos de 14 tipos) */
void unitpts_material_points(uint32_t id, uint32_t exp9, uint32_t *out14);

/* premio de tipo 28 (puntos de serie): 1 si existe y se dio */
int unitpts_award(uint32_t award_id, uint32_t count);
/* qué da el premio: serie, tipo y valor por unidad; 0 si no existe */
int unitpts_award_info(uint32_t award_id, uint32_t *series, int *type, uint32_t *value);
const char *unitpts_type_name(int type);   /* «EXP», «LB», «HP»… «SPR» */

void unitpts_move(uint32_t from, uint32_t to);   /* al despertar: los pots siguen a la unidad */
void unitpts_clear(uint32_t id);                 /* se gastó la última copia */

void unitpts_write(FILE *f);   /* 'UPT1' */
int unitpts_read(FILE *f);
#endif
