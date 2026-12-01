#!/usr/bin/env python3
"""Cuántos de cada objeto caben en el Item Set (F_ITEM_MST DnCP52Jk = CarryMaxNum) -> itemset.dat (FCRY).

En el original (ItemMst::getCarryMaxNum, ItemCarryNumSelectScene, GameUtils::carryItemFull) cada hueco del Item Set
lleva como mucho CarryMaxNum de su objeto: Potion 10, Hi-Potion 7, X-Potion 5, Elixir 1… Un objeto con 0 no se
puede llevar a la pelea. Solo se guardan los que tienen más de 0 (unos 140).

FCRY: '<4sI' + n × '<II' (id, CarryMaxNum), ordenado por id.

Uso: build_itemset.py CARPETA_MST itemset.dat
"""
import json
import struct
import sys


def main(mst, out):
    rows = []
    for line in open(f'{mst}/F_ITEM_MST.ndjson', encoding='utf-8'):
        r = json.loads(line)
        n = int(r.get('DnCP52Jk') or 0)
        if n > 0:
            rows.append((int(r['tL6G9egd']), n))
    rows.sort()
    open(out, 'wb').write(struct.pack('<4sI', b'FCRY', len(rows)) + b''.join(struct.pack('<II', *x) for x in rows))
    print(f'{out}: {len(rows)} objetos que se pueden llevar a la pelea')


if __name__ == '__main__':
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(*sys.argv[1:3])
