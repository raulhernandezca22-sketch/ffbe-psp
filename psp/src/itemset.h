/* Item Set: los 10 huecos de objetos que se llevan a la pelea (UserCarryItemInfoList del original).
 *
 * Núcleo compartido (PSP y Switch): solo C estándar, sin nada de la consola.  Las reglas salen de libgame.so:
 *  - cada hueco guarda un objeto y su cantidad (UserCarryItemInfo: dispOrder, itemId, itemNum);
 *  - cuántos caben de cada objeto: ItemMst::getCarryMaxNum (F_ITEM_MST DnCP52Jk; Potion 10, Hi-Potion 7…);
 *    un objeto con 0 no se puede llevar (ItemCarrySelectScene::onTouchItem);
 *  - el deslizador de cantidad llega a min(lo que queda en la bolsa + lo que ya lleva ese hueco, CarryMaxNum,
 *    99 999) (ItemCarryNumSelectScene::setLayout);
 *  - en la pelea, usar uno baja el hueco (UserCarryItemInfo::useItem) y el hueco se queda aunque llegue a 0;
 *  - «Restock» (GameUtils::carryItemFull) rellena cada hueco hasta su CarryMaxNum con lo que hay en la bolsa;
 *  - «Reset» (GameUtils::resetCarryItem) vacía todos los huecos y lo devuelve a la bolsa.
 *
 * Forzado por la PSP: el inventario (items.c) cuenta todo lo que se tiene; lo del Item Set es una parte de eso
 * y «la bolsa» = lo que se tiene - lo que va en el Item Set (en el original son dos listas). */
#ifndef ITEMSET_H
#define ITEMSET_H

#include <stdint.h>
#include <stdio.h>

#define ITEMSET_SLOTS 10
#define ITEMSET_NUM_MAX 99999

typedef struct { uint32_t id; int count; } ItemSetSlot;

/* itemset.dat (FCRY, tools/build_itemset.py): cuántos caben de cada objeto.  Devuelve cuántos leyó. */
int itemset_load_max(const char *path);
int itemset_carry_max(uint32_t id);              /* 0: no se puede llevar */

const ItemSetSlot *itemset_slot(int slot);
int itemset_carried(uint32_t id);                /* suma de los huecos con ese objeto */
int itemset_free(uint32_t id);                   /* lo que queda en la bolsa */
int itemset_slot_max(int slot, uint32_t id);     /* tope del deslizador para ese hueco y objeto */
void itemset_put(int slot, uint32_t id, int count);   /* count 0 = vaciar el hueco */
void itemset_reset(void);
int itemset_restock(void);                       /* 1 si se rellenó algo */
int itemset_active(void);                        /* huecos con objeto */
void itemset_clear(void);                        /* partida nueva */

/* Lo que no cuadra (se vendió o se gastó en otra cosa): cada hueco baja hasta lo que se tiene. */
void itemset_sanitize(void);

/* En la pelea */
int itemset_battle_count(uint32_t id);           /* lo que queda de ese objeto en los huecos */
int itemset_battle_use(uint32_t id);             /* gasta uno (hueco e inventario); 0 si no queda */

/* save.dat, bloque 'IST1' */
void itemset_write(FILE *f);
int itemset_read(FILE *f);                       /* 0 si el bloque no está (partidas de antes) */
/* Partidas de antes del Item Set: se llenan los huecos con los objetos de batalla que se tienen, para que no
 * se queden de golpe sin objetos en la pelea (decisión de la PSP, no del original). */
void itemset_autofill(void);

#endif
