# Cómo armar FFBE PSP desde cero (para jugadores y beta testers)

El proyecto **no reparte nada de Square Enix**: ni sprites, ni música, ni datos del juego. Cada quien convierte su
propia copia de los datos que trae el repo exvius-offline. Este documento dice cómo, y qué parte ya está
automatizada.

## Lo que hace falta

- Una PC con Python 3.10+ (con `Pillow` y `numpy`), `curl` y `ffmpeg`, y unos 30 GB libres para el trabajo.
- El toolchain de la PSP (`pspdev`) para compilar el EBOOT, o el EBOOT ya compilado (el código sí se puede repartir).
- Una PSP-2000 / 3000 / Go con firmware personalizado (ARK-4 o PRO/LME) y una memoria de 16 GB o más
  (con los datos comprimidos el juego ocupa unos 8 GB: 2.4 GB el ISO y 6 GB los efectos de pelea), o PPSSPP.

## Pasos

```
git clone https://github.com/Elvlin/exvius-offline REPO
python3 tools/build_all.py REPO FFBEBATTLE
```

Hace falta también `git` (la etapa de sprites baja del volcado público DaddyRaegen/ffbe_asset_dump, con un clon
parcial, los monstruos de eventos de Global que no vienen en los .cpk del repo).

`build_all.py` baja del repo solo los archivos que necesita (por rango HTTP, con `tools/repo_fetch.py`; no hace
falta bajar los ~18 GB de los paquetes) y corre las herramientas en orden. Al final, copia el `EBOOT.PBP` (del
Release o compilado) dentro de `FFBEBATTLE`; cómo pasarla a la PSP o a PPSSPP está en
[INSTALACION.md](INSTALACION.md).

## Si el armado falla

- **Vuelve a correr el mismo comando.** Cada etapa reutiliza lo que ya bajó, así que sigue donde se quedó. Para
  repetir solo una etapa: `--etapas sprites` (etapas: indice, mst, datos, sprites, batalla, mapas, sonido,
  interfaz, videos).
- En Windows usa `python` en vez de `python3` e instala Git for Windows, curl (ya viene en Windows 10/11) y ffmpeg,
  todos en el PATH. El script revisa todo esto antes de empezar y dice qué falta.
- `git checkout ... returned non-zero exit status 255` en la etapa sprites (Windows): corregido el 29 nov 2026.
  Actualiza `tools/` (vuelve a bajar el repo o `git pull`) y corre el mismo comando: ahora reintenta, baja en lotes
  chicos y, si algún monstruo de eventos aún no baja, sigue sin él.
- `[WinError 32] The process cannot access the file` en la etapa sonido, o `FileNotFoundError: [WinError 2]` en
  la etapa videos (Windows): corregido el 1 dic 2026. Actualiza `tools/` y corre solo esas dos etapas:
  `python ffbe-psp\tools\build_all.py exvius-offline FFBEBATTLE --etapas sonido,videos`.
- Desde el 1 dic 2026 el script recuerda qué etapas terminaron (`_trabajo/etapas_hechas.json`): al volver a correr
  el mismo comando se las salta y empieza en la que falló. `--todo` rehace todo.
- Para guardar toda la salida en un archivo para un Issue (PowerShell):
  `python ffbe-psp\tools\build_all.py exvius-offline FFBEBATTLE 2>&1 | Tee-Object -FilePath build_log.txt`
- `error: unable to read sha1 file of monster_animated/...` en la etapa sprites (Windows): corregido el 30 nov
  2026. Los monstruos de eventos ahora bajan directo por HTTP. Actualiza `tools/` y corre el mismo comando.
- `json.decoder.JSONDecodeError: Extra data: line 1 column 8` en la etapa batalla: corregido el 30 nov 2026
  (exvius-offline v0.1.93 cambió el encabezado de sus tablas .tsv). Actualiza `tools/` y corre el mismo comando.
- Usa las herramientas más nuevas del repositorio (`git pull` o *Code → Download ZIP*), no el zip "Source code"
  de un Release: ese se queda como estaba el día del Release y no trae estas correcciones.
- Si abres un Issue, adjunta todo lo que salió en la consola.

## Qué etapas están automatizadas (27 nov 2026)

| Etapa | Qué hace | Estado |
|---|---|---|
| indice | lee el directorio de los 23 paquetes del repo | ✅ |
| mst | baja `static/mst_decoded` y `static/text_decoded` | ✅ |
| datos | rank, recipes, quests, morale, unitup, unitpts, spchal, itemcap, itemset, leader, login, expedition, vcards, exchange, gates, modes, challenges, gacha (+ box, select, gachafx), tfa, library (+ library/ con los fondos de la galería) | ✅ (comprobado: salen byte a byte iguales a los probados) |
| batalla | battle.dat, passives.dat, items.dat, ai.dat, fields.dat, bgids.dat, music.dat, missions.dat, scripts.dat, espers (espers.dat, espers.pak comprimido y miniaturas; iguales a los probados) | ✅ (comprobado: iguales a los probados; missions.dat solo cambia en los nombres de reserva, ahora en inglés). Necesita antes los monstruos convertidos en `FFBEBATTLE/monsters` |
| sprites | unidades (`units_lo`), monstruos (+ los de eventos de Global del volcado público DaddyRaegen/ffbe_asset_dump, con `git`), fondos (`bgs`), Vision Cards (`vcards`), ya comprimidos | ✅ (27 nov 2026; baja ~2.5 GB de .cpk) |
| mapas | pueblos (con sus eventos), personajes de campo, exploraciones, escenas, mapas del mundo, estandartes del Vórtice, mapas de World of Visions, efectos de mapa, todo comprimido (`tools/build_mapas.py`, reanudable con `--desde`) | ✅ (27 nov 2026; baja ~4 GB) |
| sonido | música (`bgm`: las de los mundos y las que piden music.dat y scripts.dat), efectos (`maps/se`: todos los cues, + `vol.dat`), sonidos de batalla (`battlese.dat`) | ✅ (27 nov 2026; ffmpeg; baja ~1.3 GB) |
| interfaz | piezas (`ui/ui.fmp`), fuente (`ui/font.uif`, de la APK del repo), iconos, iconos de unidades, fuentes de números (`fonts/`), rótulos de batalla (`maps/fx/battle_animation__*`), tutoriales de Help (`tutorials.dat` + `tuto/`, `build_tutorials.py`) | ✅ (27 nov 2026; byte a byte iguales) |
| efectos | efectos BISHAMON horneados (`fx/`; ~13 h y 6 GB, opcional) | pendiente |
| videos | videos de invocación (`espers/movies`, 60) de la historia (`movies`: `build_story_movies.py`) y de Limit Burst + `lbmovies.dat` (`build_lb_movies.py`) | ✅ (27 nov 2026; ffmpeg; byte a byte iguales) |

Mientras una etapa esté pendiente, cada herramienta de `tools/` trae su propio «Uso:» en la cabecera.

## Antes de repartir una beta

Lo que falta para que un beta tester pueda jugar sin ayuda (27 nov 2026):

1. ~~Automatizar las etapas~~ ✅ (27 nov 2026): `build_all.py` arma todo menos los efectos de pelea BISHAMON (`fx/`, opcionales).
2. ~~Probar en una PSP real~~ ✅ (28 nov 2026): corre en una PSP-3000 con ARK-4 como homebrew; se ajustaron el
   sonido, la memoria y las cargas con lo que se vio ahí.
3. Jugar una partida nueva desde el tutorial hasta el final del capítulo 1 sin trucos de prueba.
4. ~~Hacer copia de la partida antes de escribirla~~ ✅ (27 nov 2026): el juego escribe `save.new` y, si salió entero, deja la partida anterior como `save.bak`; si `save.dat` falta o está dañado, carga `save.new` o `save.bak`.
5. ~~Subir el código a GitHub~~ (28 nov 2026): README, [INSTALACION.md](INSTALACION.md), plantillas de Issues
   (reporte de falla y opinión) y el EBOOT en Releases.

## Comprimir los datos y armar el ISO (27 nov 2026)

> En la PSP real el juego va como **homebrew** (carpeta en `PSP/GAME/`), no como ISO: ARK-4 no le da la memoria
> grande a los ISO y la PSP-3000 dio el error 80010002. El ISO queda para PPSSPP. La compresión sí se usa en las
> dos formas (`build_all.py` ya la hace).

Forzado por la PSP: la Memory Stick es FAT32 (ningún archivo de más de 4 GB) y lee despacio, así que los mapas
y los paquetes de sprites van comprimidos (zlib; el juego los descomprime al leerlos) y el juego se reparte en un
ISO más una carpeta en la memoria:

```
python3 tools/fmp_link.py zip FFBEBATTLE/maps/*.fmp FFBEBATTLE/maps/*/*.fmp        # mapas: 2 GB → 0.6 GB
python3 tools/fmp_link.py zippak FFBEBATTLE/units_lo/*.pak FFBEBATTLE/monsters/*.pak \
        FFBEBATTLE/bgs/*.pak FFBEBATTLE/vcards/*.pak FFBEBATTLE/espers/espers.pak   # 3.5 GB → 0.5 GB
python3 tools/build_iso.py FFBEBATTLE FFBE_PSP.iso --extra FFBEPSP              # ISO de 2.4 GB
```

- `FFBE_PSP.iso` va en `ISO/` de la memoria (o se abre con PPSSPP). Lleva el EBOOT, todos los datos y todas
  las carpetas menos `fx/` (6 GB de efectos de pelea, que no caben con lo demás en 4 GB).
- La carpeta `FFBEPSP` (con `fx/` adentro) va en la **raíz** de la memoria: `ms0:/FFBEPSP/` (`ef0:/FFBEPSP/` en
  la PSP Go). Ahí también se guarda la partida (`save.dat`), porque el ISO no se puede escribir. Sin `fx/` el
  juego funciona igual, solo que sin los efectos de las habilidades.
- Para seguir una partida del EBOOT, copia su `save.dat` a `ms0:/FFBEPSP/save.dat`.
- `build_iso.py --segundos N` para a los N segundos y sigue donde se quedó al volver a correrlo (sirve en
  máquinas lentas); el resultado es el mismo byte a byte.

**Probado en PPSSPP** (27 nov 2026): el ISO arranca («FFBP00001 : FFBE PSP»), partida nueva desde el tutorial,
la invocación del tutorial da a Dark Fina 5★ y la partida queda en `ms0:/FFBEPSP/`. **En la PSP real está por
probar**: que el firmware acepte el EBOOT.BIN sin firmar dentro del ISO y los nombres de más de 31 letras de
`maps/fx` y `bgm` (si fallan, `--fuera maps,bgm` los deja en `ms0:/FFBEPSP/`).

## Datos que no vienen en el repo de Elvlin (27 nov 2026)

Los sprites de 383 monstruos de eventos de Global (los que usan las misiones reconstruidas) salen del volcado
público [DaddyRaegen/ffbe_asset_dump](https://github.com/DaddyRaegen/ffbe_asset_dump):

```
git clone --filter=blob:none --no-checkout https://github.com/DaddyRaegen/ffbe_asset_dump DUMP
cd DUMP && git checkout HEAD -- monster_animated monster_animated_csv     # o solo los ids que falten
python3 tools/convert_units.py DUMP salida_monstruos2 --kind monster --scale 0.75
python3 tools/pack_units.py salida_monstruos2 FFBEBATTLE/monsters --max-mb 23 --name monsters2
python3 tools/fmp_link.py zippak FFBEBATTLE/monsters/monsters2_*.pak
```

Después se vuelve a correr la etapa `batalla` de `build_all.py` (las misiones de eventos solo entran si sus
monstruos tienen sprite). El arte de los estandartes: `python3 tools/build_gacha_art.py REPO MST TEXTOS indice.json FFBEBATTLE`.
