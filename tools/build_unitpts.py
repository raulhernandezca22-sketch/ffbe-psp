#!/usr/bin/env python3
"""Puntos de mejora de las unidades (Enhancement Points, v0.1.93) -> unitpts.dat (FUP1).

Reglas del servidor del repo (`exvius_actions_shops.py`, ver docs/ANALISIS.md, «Puntos de mejora»):
  * 14 tipos de punto: EXP, DOPING_LB, DOPING_HP..DOPING_MND (pots) y MAX_LIMIT_EX_HP..MND (MAX STATS);
    un banco común (serie 0) y uno por serie de unidad (UnitMst woghJa61); la EXP solo va al común;
  * `convert_material_units`: las unidades con useType (2odVXyT8) = 1 se vuelven puntos; papel (27GkYdEu) 9 = EXP
    (la EXP de fusión, se convierten solas), 12 = pots (Y2X8d5R7 en HP..SPR y 1Rf2VDoI en LB), 13 = MAX STATS
    (Y2X8d5R7); 12 y 13 solo cuando se pide;
  * `unit_use_point`: cada estadística de UnitMst (em5hx4FX HP, L0MX7edB MP, o7Ynu1XP ATK, 6tyb58Kc DEF,
    Y9H6TWnv MAG, sa8Ewx3H SPR) es «base,máximo,tope de pots,tope de MAX STATS»; pots <= tope + MAX STATS puestos;
  * premios de tipo 28 (`series_point_award`, F_UNIT_SERIES_POWER_UP_POINT_MST): RvN2W9Qx id, woghJa61 serie,
    K5LEG0Da tipo, Yc8Mm6y7 valor.

FUP1: u32 n topes, n unidades, n materiales, n premios; topes de 24 B (6 × u16 pots, 6 × u16 MAX STATS);
unidades de 8 B (id, u16 índice del tope, 0) ordenadas por id; materiales de 24 B (id, u8 papel, 3 × 0, u32 LB,
6 × u16) ordenados por id; premios de 16 B (id, serie, u8 tipo 0..13, 3 × 0, u32 valor) ordenados por id.

Uso: build_unitpts.py CARPETA_MST unitpts.dat
"""
import json
import struct
import sys

STATS = ('em5hx4FX', 'L0MX7edB', 'o7Ynu1XP', '6tyb58Kc', 'Y9H6TWnv', 'sa8Ewx3H')
POINT_TYPES = ('EXP', 'DOPING_LB', 'DOPING_HP', 'DOPING_MP', 'DOPING_ATK', 'DOPING_DEF',
               'DOPING_INT', 'DOPING_MND', 'MAX_LIMIT_EX_HP', 'MAX_LIMIT_EX_MP',
               'MAX_LIMIT_EX_ATK', 'MAX_LIMIT_EX_DEF', 'MAX_LIMIT_EX_INT', 'MAX_LIMIT_EX_MND')


def rows(path):
    with open(path, encoding='utf-8') as f:
        for line in f:
            yield json.loads(line)


def num(v, d=0):
    try:
        return int(v)
    except (TypeError, ValueError):
        return d


def main(mst, out):
    caps, cap_index, units, mats = [], {}, [], []
    for r in rows(f'{mst}/F_UNIT_MST.ndjson'):
        uid = num(r['3HriTp6B'])
        pots, doors = [], []
        for t in STATS:
            d = [num(x) for x in str(r.get(t) or '').split(',')] + [0, 0, 0, 0]
            pots.append(min(max(d[2], 0), 65535))
            doors.append(min(max(d[3], 0), 65535))
        key = tuple(pots + doors)
        if any(key):
            if key not in cap_index:
                cap_index[key] = len(caps)
                caps.append(key)
            units.append((uid, cap_index[key]))
        roles = set(str(r.get('27GkYdEu') or '').split(','))
        if str(r.get('2odVXyT8')) == '1' and roles & {'9', '12', '13'}:
            role = 9 if '9' in roles else 12 if '12' in roles else 13
            vals = [num(x) for x in str(r.get('Y2X8d5R7') or '').split(',') if x.strip().isdigit()]
            vals = (vals + [0] * 6)[:6]
            mats.append((uid, role, num(r.get('1Rf2VDoI')) if role == 12 else 0, vals))
    awards = []
    for r in rows(f'{mst}/F_UNIT_SERIES_POWER_UP_POINT_MST.ndjson'):
        kind = r.get('K5LEG0Da')
        if kind in POINT_TYPES and str(r.get('Yc8Mm6y7', '')).isdigit():
            awards.append((num(r['RvN2W9Qx']), num(r['woghJa61']), POINT_TYPES.index(kind), num(r['Yc8Mm6y7'])))
    units.sort()
    mats.sort()
    awards.sort()
    blob = struct.pack('<4sIIII', b'FUP1', len(caps), len(units), len(mats), len(awards))
    blob += b''.join(struct.pack('<12H', *c) for c in caps)
    blob += b''.join(struct.pack('<IHH', uid, i, 0) for uid, i in units)
    blob += b''.join(struct.pack('<IB3xI6H', uid, role, lb, *[min(v, 65535) for v in vals])
                     for uid, role, lb, vals in mats)
    blob += b''.join(struct.pack('<IIB3xI', i, s, k, v) for i, s, k, v in awards)
    with open(out, 'wb') as f:
        f.write(blob)
    print(f'{out}: {len(caps)} topes, {len(units)} unidades, {len(mats)} materiales, {len(awards)} premios de serie')


if __name__ == '__main__':
    main(*sys.argv[1:3])
