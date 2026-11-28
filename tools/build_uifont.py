#!/usr/bin/env python3
"""Fuente de los menús: FOT-SkipStd-E.otf (la del juego: assets/font/ de static/client/game-assets.apk del repo)
rasterizada para la PSP -> ui/font.uif.

Cada letra (Latin-1, 32..255) en una celda de 16 × 16 de un atlas de 256 × 256 RGBA: blanco con contorno negro
de 1 px (los textos del juego llevan borde), para que el color de render_text tiña el relleno y el borde quede
negro.  'UIF1', u8 celda, u8 tamaño, u8 subida (px de arriba de la celda a la línea de mayúsculas), u8 0,
256 avances en px, y los píxeles.

Uso: build_uifont.py FUENTE.otf SALIDA.uif [tamaño]
"""
import struct
import sys

from PIL import Image, ImageDraw, ImageFont


def main(src, out, size=9):
    size = int(size)
    font = ImageFont.truetype(src, size)
    cell = 16
    atlas = Image.new('RGBA', (cell * 16, cell * 16), (0, 0, 0, 0))
    adv = bytearray(256)
    cap_top = font.getbbox('H')[1]
    for code in range(32, 256):
        if 127 <= code < 160:
            continue
        ch = chr(code)
        g = Image.new('RGBA', (cell, cell), (0, 0, 0, 0))
        d = ImageDraw.Draw(g)
        d.text((1, 1), ch, font=font, fill=(255, 255, 255, 255), stroke_width=1, stroke_fill=(0, 0, 0, 255))
        atlas.paste(g, ((code % 16) * cell, (code // 16) * cell))
        adv[code] = max(1, min(cell, int(round(font.getlength(ch))) + 1))
    adv[32] = max(3, int(round(font.getlength(' '))))
    blob = struct.pack('<4sBBBB', b'UIF1', cell, size, cap_top + 1, 0) + bytes(adv) + atlas.tobytes()
    open(out, 'wb').write(blob)
    print(out, len(blob), 'B; subida', cap_top + 1)


if __name__ == '__main__':
    main(*sys.argv[1:])
