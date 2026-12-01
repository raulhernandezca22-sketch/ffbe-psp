/* REPEAT de la pelea: guardar lo que hizo cada unidad en la vuelta y repetirlo (BattleSaveRepeat,
 * PlayerUnit::setRepeatConfirmInfo / updateRepeatReplayFrameCount del original).
 *
 * Núcleo compartido (PSP y Switch): solo C estándar.  Este módulo solo guarda y reparte los datos; quien pelea
 * (battle_main.c) avisa de cada acción con rep_note() y, durante la repetición, pregunta a cada unidad con
 * rep_due() si ya le toca y la ejecuta.
 *
 * Reglas (libgame.so):
 *  - por unidad se guarda su acción (ataque, habilidad o magia —también las de un lanzamiento múltiple, una tras
 *    otra—, objeto, LB, defensa o invocación), a quién iba y en qué cuadro empezó (BATTLE_REPEAT_INFO_*: «Attack»,
 *    «Guard», «None», «Start Frame: N»);
 *  - REPEAT hace que cada una vuelva a hacer lo mismo en el mismo cuadro contado desde la primera acción de la
 *    vuelta («Repeat Type» = 1, isBattleRepeatOperationReplay), así las cadenas salen igual;
 *  - una unidad que no hizo nada («None») no actúa; lo repetido se guarda otra vez, así REPEAT se puede apretar
 *    vuelta tras vuelta;
 *  - lo guardado sigue al pasar de una pelea a otra (BATTLE_SAVE_KEY_REPEAT); aquí, mientras el juego esté
 *    abierto y la unidad sea la misma en ese puesto.
 * Los cuadros son de la pelea (con ▶▶ se cuentan dos por cuadro de la pantalla). */
#ifndef BATTLEREP_H
#define BATTLEREP_H

#include <stdint.h>

#define REP_UNITS 6
#define REP_ACTS 8

enum { REP_NONE, REP_ATTACK, REP_SKILL, REP_ITEM, REP_LB, REP_GUARD, REP_ESPER };

typedef struct {
    uint8_t kind;
    int8_t ally;      /* aliado al que iba (−1 = ninguno) */
    int8_t enemy;     /* enemigo al que iba (−1 = ninguno) */
    uint8_t pad;
    uint32_t id;      /* habilidad (la del menú) u objeto */
    uint32_t frame;   /* cuadro en que empezó, desde la primera acción de la vuelta */
} RepAct;

typedef struct { uint32_t unit_id; int n; RepAct a[REP_ACTS]; } RepUnit;

void rep_turn_begin(void);                 /* empieza la vuelta del grupo: cuadro 0 */
void rep_turn_end(void);                   /* acaba la vuelta del grupo: lo hecho pasa a ser lo que se repite */
void rep_tick(void);                       /* un cuadro de la pelea durante la vuelta del grupo */
void rep_note(int unit, uint32_t unit_id, int kind, uint32_t id, int ally, int enemy);
void rep_forget(void);                     /* nada guardado (partida nueva) */

int rep_have(void);                        /* ¿hay algo que repetir? */
const RepUnit *rep_last(int unit);         /* lo que se repetiría (para «Repeat Details») */

int rep_start(const uint32_t *unit_ids);   /* empieza a repetir ahora; unit_ids[REP_UNITS] = quién está en cada puesto */
int rep_running(void);
void rep_stop(void);
/* ¿Le toca ya a la unidad su siguiente acción repetida?  1 y la copia en *out; quien pelea la ejecuta y llama a
 * rep_done(unit).  Si la unidad ya no puede actuar, rep_skip(unit) tira lo que le quedaba. */
int rep_due(int unit, RepAct *out);
void rep_done(int unit);
void rep_skip(int unit);

#endif
