#!/usr/bin/env python3
"""Leader skills (LS) de las unidades -> leader.dat (FLS1).

En el original (libgame.so): UnitMst Uv6Rj1b0 = id de la LS; F_LEADER_SKILL_MST: Uv6Rj1b0 id, SVT5aU9n condiciones,
Ga5V42LZ habilidad (F_ABILITY_MST, con su nombre y su descripción corta). BattleUtils::checkLeaderSkillCategory parte
las condiciones así: '@' separa grupos (uno por efecto de la habilidad: «… o …»), '&' separa partes que se tienen que
cumplir todas, y ':' separa categorías de unidad (UnitMst GPUkhv72) de las que basta una. Tipos de la habilidad:
  1001  (ATK, DEF, MAG, SPR, HP, MP en %) por grupo, separados con '@' igual que las condiciones;
  20001 «GL passive»: p0..p5 = valor normal & valor en peleas con barra de moral; p6 / p7 = categorías (':').

FLS1, little endian:
  '<4s5I' magic, unidades con LS, LS, unidades con categorías, 0
  unidades con LS: n × '<II' (unidad, índice de la LS), por unidad
  LS: n × registro de 680 B:
     '<IIBB6x' id, habilidad, tipo (1 = 1001, 2 = 20001), grupos
     nombre[40], descripción[256]
     2 grupos × (partes u8, largo de cada parte 4 × u8, 3 B, 4 × 8 × u32 categorías, 6 × i32 normal, 6 × i32 moral)
  categorías: n × '<I' unidad + '<B3x' cuántas + 8 × u32, por unidad

Uso: build_leader.py CARPETA_MST CARPETA_TEXTOS leader.dat
"""
import json
import struct
import sys
from pathlib import Path

PARTS, IDS, GROUPS = 4, 8, 2


def ndjson(p):
    return [json.loads(l) for l in open(p, encoding='utf-8') if l.strip()]


def latin(text, size):
    t = (text or '').replace('’', "'").replace('—', '-').replace('–', '-')
    return t.encode('latin-1', 'replace')[:size - 1].ljust(size, b'\0')


def ints(s):
    return [int(x) for x in s.split(':') if x.strip().lstrip('-').isdigit()]


def group_bytes(cond, normal, morale):
    parts = [ints(p) for p in cond.split('&') if p][:PARTS] if cond else []
    for p in parts:
        assert len(p) <= IDS, cond
    head = struct.pack('<B4B3x', len(parts), *[len(parts[i]) if i < len(parts) else 0 for i in range(PARTS)])
    ids = b''.join(struct.pack('<8I', *(parts[i] + [0] * (IDS - len(parts[i])) if i < len(parts) else [0] * IDS))
                   for i in range(PARTS))
    return head + ids + struct.pack('<6i', *normal) + struct.pack('<6i', *morale)


GROUP_SIZE = 8 + PARTS * IDS * 4 + 48


def main(mst, txt, out):
    mst, txt = Path(mst), Path(txt)
    names, descs = {}, {}
    for r in ndjson(txt / 'F_TEXT_ABILITY_NAME.ndjson'):
        names[r['key'].rsplit('_', 1)[-1]] = r['v'][0]
    for r in ndjson(txt / 'F_TEXT_ABILITY_EXPLAIN_SHORT.ndjson'):
        descs[r['key'].rsplit('_', 1)[-1]] = r['v'][0]
    abilities = {r['Ga5V42LZ']: r for r in ndjson(mst / 'F_ABILITY_MST.ndjson')}
    leaders = ndjson(mst / 'F_LEADER_SKILL_MST.ndjson')
    index, recs, skipped = {}, [], 0
    for r in leaders:
        ab = abilities.get(r['Ga5V42LZ'])
        if not ab:
            skipped += 1
            continue
        types = ab['2kq0BpnD'].split('@')
        params = ab['Ha9G5sCS'].split('@')
        groups = []
        if all(t == '1001' for t in types):
            kind = 1
            conds = r['SVT5aU9n'].split('@')
            for i, (c, p) in enumerate(zip(conds, params)):
                v = [int(x) for x in p.split(',')[:6]] + [0] * 6
                groups.append(group_bytes(c, v[:6], v[:6]))
        elif types == ['20001']:
            kind = 2
            p = params[0].split(',')
            normal, morale = [], []
            for x in p[:6]:
                a = x.split('&')
                normal.append(int(a[0] or 0))
                morale.append(int(a[1] if len(a) > 1 else a[0] or 0))
            groups.append(group_bytes(p[6] if len(p) > 6 else r['SVT5aU9n'], normal, morale))
        else:
            skipped += 1
            continue
        groups = groups[:GROUPS]
        index[r['Uv6Rj1b0']] = len(recs)
        aid = r['Ga5V42LZ']
        rec = (struct.pack('<IIBB6x', int(r['Uv6Rj1b0']), int(aid), kind, len(groups)) + latin(names.get(aid, ''), 40)
               + latin(descs.get(aid, ''), 256) + b''.join(groups) + b'\0' * (GROUP_SIZE * (GROUPS - len(groups))))
        recs.append(rec)
    units, cats = [], []
    for u in ndjson(mst / 'F_UNIT_MST.ndjson'):
        uid = int(u['3HriTp6B'])
        ls = u.get('Uv6Rj1b0', '0')
        if ls in index:
            units.append((uid, index[ls]))
        c = [int(x) for x in str(u.get('GPUkhv72') or '').split(',') if x.strip().isdigit()][:8]
        if c:
            cats.append((uid, c))
    units.sort()
    cats.sort()
    with open(out, 'wb') as f:
        f.write(struct.pack('<4s5I', b'FLS1', len(units), len(recs), len(cats), 0, 0))
        for u in units:
            f.write(struct.pack('<II', *u))
        for rec in recs:
            assert len(rec) == 16 + 40 + 256 + GROUP_SIZE * GROUPS, len(rec)
            f.write(rec)
        for uid, c in cats:
            f.write(struct.pack('<IB3x', uid, len(c)) + struct.pack('<8I', *(c + [0] * (8 - len(c)))))
    print(f'{out}: {len(recs)} leader skills ({skipped} sin datos o de otro tipo), {len(units)} unidades con LS, '
          f'{len(cats)} con categorías')


if __name__ == '__main__':
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    main(*sys.argv[1:4])
