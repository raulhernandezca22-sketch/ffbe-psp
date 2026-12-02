# FFBE PSP

**Final Fantasy Brave Exvius para PSP**: un *demake* hecho por fans de la versión offline del juego
([Elvlin/exvius-offline](https://github.com/Elvlin/exvius-offline)), lo más fiel posible al original, para la
PSP-2000 / 3000 / Go con firmware personalizado y para PPSSPP.

> **English version:** [raulhernandezca22-sketch/ffbe-psp-en](https://github.com/raulhernandezca22-sketch/ffbe-psp-en).
> A fan-made PSP demake of Final Fantasy Brave Exvius, based on the offline server project exvius-offline. This repository holds **code and tools
> only**: you build the game data from your own copy of exvius-offline with `tools/build_all.py`
> (see [docs/COMO_CONSTRUIR.md](docs/COMO_CONSTRUIR.md)). Bug reports and feedback are welcome in *Issues*.

**Estado:** beta (noviembre de 2026). Funciona en PPSSPP y en una PSP-3000 real con ARK-4.

---

## Qué trae

- **Historia completa**: mundos, regiones, mazmorras y misiones con sus oleadas reales, escenas de historia,
  pueblos con sus eventos, exploraciones y los videos de la historia.
- **Batalla** por turnos como la del original: cadenas, Limit Bursts (con sus videos), espers e invocaciones (con
  sus videos), rupturas, estados, IA de los monstruos, guiones de los jefes, AUTO y Auto Limit Burst, REPEAT
  (repite la vuelta anterior con sus tiempos) y tres velocidades (▶ / ▶▶ / ▶▶▶).
- **Item Set**: los 10 huecos de objetos que se llevan a la pelea, con su tope por objeto (Potion 10, Hi-Potion
  7…), Restock y Reset (MENU → Items → Item Set).
- **Unidades**: equipo, materia, mejorar con puntos (Level Up, Stat Boost / pots, MAX STATS y Bulk; las unidades
  material se vuelven puntos), fusión, despertar, convertir, vender, confianza (TMR/STMR), Vision Cards.
- **Grupos**: Party 1..10, líder con su Leader Skill, 30 huecos para guardar y cargar un grupo con su equipo y su
  esper (Load / Save), y la pantalla antes de salir con el grupo y los objetos del Item Set.
- **Invocaciones** (estandartes del repo), tiendas, tiendas de intercambio, fabricación, expediciones, Vórtice
  dimensional, Clash of Wills, misiones secundarias, retos, premios diarios, buzón.
- **Guides** (la Library del juego), **Help** (los 64 tutoriales con imágenes del original) y una guía de
  «lo que sigue» en la historia.
- **Options** como las del original (sonido, diálogos con Auto / Skip, efectos de exploración y de batalla…) y
  **Save Data** con 3 ranuras, la copia anterior y partida nueva.

Lo que en el original dependía de la pantalla táctil o del servidor está adaptado a los botones de la PSP o no
está (ver [Limitaciones](#limitaciones)).

## Qué necesitas

| | |
|---|---|
| Consola | PSP-2000, 3000 o Go con firmware personalizado (**ARK-4** recomendado; PRO / LME también). La PSP-1000 no tiene memoria suficiente. O **PPSSPP** reciente en PC o Android (probado con la 1.20). |
| Memoria | Memory Stick de **16 GB o más** (FAT32). Los datos ocupan ~3.5 GB, más ~6 GB opcionales de efectos de pelea. |
| PC | Para armar los datos: Python 3.10+ con Pillow y numpy, `git`, `curl`, `ffmpeg` y ~30 GB libres. |

## Instalación rápida

1. Descarga el `EBOOT.PBP` de la página de [Releases](../../releases).
2. Arma los datos del juego en tu PC con tu copia de exvius-offline (una sola vez, tarda unas horas). Usa siempre
   las **herramientas más nuevas** de este repositorio (`git clone` o *Code → Download ZIP*), no el zip "Source
   code" de un Release: ese se queda congelado y no recibe las correcciones del armado. En Windows escribe
   `python` en vez de `python3`.
   ```
   git clone https://github.com/raulhernandezca22-sketch/ffbe-psp
   git clone https://github.com/Elvlin/exvius-offline
   python3 ffbe-psp/tools/build_all.py exvius-offline FFBEBATTLE
   ```
   Si se detiene, vuelve a correr el mismo comando: sigue donde se quedó. Antes actualiza las herramientas
   (`git -C ffbe-psp pull`).
3. Copia a la Memory Stick:
   ```
   ms0:/PSP/GAME/FFBEBATTLE/EBOOT.PBP
   ms0:/PSP/GAME/FFBEBATTLE/...        (todo lo que sacó build_all.py, menos fx/)
   ms0:/FFBEPSP/fx/                    (opcional: los efectos de pelea)
   ```
4. En la PSP: Juego → Memory Stick → **FFBE PSP**.

La guía completa, con PPSSPP, la PSP Go y qué hacer si algo falla, está en
[docs/INSTALACION.md](docs/INSTALACION.md).

## Recomendaciones

- **ARK-4** al día. El juego ya pide la CPU a 333 MHz al arrancar; si tu CFW tiene la velocidad forzada para
  los homebrew, ponla en *Default* o en 333/166. No la subas más que eso.
- Sin plugins de pantalla o de trucos activos la primera vez que lo pruebes.
- Una Memory Stick rápida (o un adaptador microSD de buena marca) acorta las cargas.
- Si quieres que vaya más fluido: *Options → Exploration Options → Background Effects* y
  *Battle Effect Options → Battle Effects* en OFF.
- En PPSSPP: backend Vulkan u OpenGL, resolución interna 2× o más, y *Fast memory* activado.

## Controles

| Dónde | Botones |
|---|---|
| Menús | Cruceta o stick: moverse (mantener repite) · ✕ aceptar · ○ volver · L / R cambiar de página o pestaña |
| Batalla | ↑↓ elegir unidad · ✕ atacar (o usar su habilidad lista) · ○ defender · △ habilidades (✕ usar ya, □ dejarla lista) · L objetos (los del Item Set) · □ Limit Burst · R cadena: todos los que faltan actúan escalonados, cada uno con su habilidad lista o atacando · ←→ objetivo · START REPEAT · SELECT AUTO · SELECT + R velocidad · SELECT + L (o L + SELECT) huir · SELECT + START terminar la vuelta |
| Grupo (Parties) | ↑↓ puesto · ✕ cambiar unidad · □ quitar · △ líder · L / R Party 1..10 · SELECT Load / Save |
| Antes de salir | ✕ salir · □ editar el grupo · △ Manage Items (Item Set) · L / R Party 1..10 · SELECT Load / Save · ○ volver |
| Enhance (mejorar) | L / R pestaña · cruceta: unidad · ✕ mejorarla · □ convertir materiales en puntos · editando: ↑↓ fila · ←→ menos / más (un nivel; 100 HP, 20 MP, 10 el resto) · □ al máximo · △ Stat Boost / MAX STATS · SELECT Bulk (todo al máximo) · ✕ o START aplicar · ○ salir |
| Item Set | Cruceta: hueco · ✕ elegir objeto y cantidad (←→ de 1 en 1, ↑↓ de 10 en 10) · □ quitar · △ Restock · START Reset |
| Mapas | Cruceta o stick: caminar · ✕ hablar / revisar · en exploraciones L + R + START: rendirse |
| Escenas | ✕ siguiente mensaje · START saltar la escena (si *Skip* está en ON) |
| Tutoriales | ←→ página · ↑↓ desplazar · ✕ siguiente · ○ cerrar |
| Diagnóstico | L + R + SELECT: memoria en uso (para reportar fallas) |

## Limitaciones

- La pantalla es de 480 × 272 y horizontal: las pantallas del original (verticales) están reacomodadas, y lo que
  se hacía tocando se hace con botones. Los tutoriales del juego muestran los gestos del teléfono.
- Sin juego en línea: no hay amigos, arena, raids en línea ni compras; los lapis salen de premios y desafíos.
- Faltan 7 videos de Limit Burst que el repo de exvius-offline no trae (5 solo de Japón y 2 de colaboraciones).
- Los efectos de pelea (`fx/`) son opcionales y tardan ~13 horas en hornearse; sin ellos el juego funciona igual,
  solo que sin las animaciones de las habilidades.
- La PSP tiene 64 MB de memoria y una Memory Stick lenta: las primeras cargas de cada pantalla tardan un poco.

Lo que se cambió por la PSP está marcado como «Forzado por la PSP» en el código y en
[docs/ANALISIS.md](docs/ANALISIS.md).

## Reportar fallas y opiniones

Abre un *Issue* con la plantilla **Reporte de falla** o **Opinión / sugerencia**. Para una falla ayuda mucho:

- Modelo de PSP y CFW (o versión de PPSSPP).
- Qué pantalla o misión, y qué hiciste antes.
- Una foto o captura.
- Los números de arriba con **L + R + SELECT** en esa pantalla.
- `log.txt` y `save.dat` de la carpeta del juego (`ms0:/PSP/GAME/FFBEBATTLE/`).

## Para desarrolladores

```
psp/battle/   el juego (C, pspdev): make → EBOOT.PBP
psp/src/      el motor (batalla, mapas, menús, video, sonido…)
tools/        convertidores y build_all.py (Python)
docs/         COMO_CONSTRUIR.md, INSTALACION.md, ANALISIS.md (cómo funciona el original y qué se hizo),
              DESARROLLO.md (bitácora)
tests/        pruebas de los convertidores
```

Compilar el EBOOT con Docker: `docker run --rm -v "${PWD}/psp:/src" -w /src/battle pspdev/pspdev make`.

## Aviso

Proyecto hecho por fans, sin fines de lucro y sin relación con Square Enix ni gumi. *Final Fantasy* y
*Final Fantasy Brave Exvius* son marcas de Square Enix. Este repositorio **no** incluye nada del juego (sprites,
música, videos, textos ni datos): cada quien los convierte de su propia copia. No subas los datos convertidos a
este repositorio ni a los Issues.

La letra de los textos es [M PLUS Rounded 1c](https://github.com/google/fonts/tree/main/ofl/mplusrounded1c)
(SIL Open Font License), elegida por parecerse a la del juego y leerse bien en la PSP.

Gracias a [Elvlin/exvius-offline](https://github.com/Elvlin/exvius-offline), a
[DaddyRaegen/ffbe_asset_dump](https://github.com/DaddyRaegen/ffbe_asset_dump) y al equipo de
[pspdev](https://github.com/pspdev).

## Apoya al autor

Este proyecto es gratuito y siempre lo será. Si te gusta mi trabajo en general y quieres apoyarme para seguir
creando cosas, puedes hacerlo en [ko-fi.com/cabraman](https://ko-fi.com/cabraman). Es un apoyo personal y
voluntario: no es un pago por este proyecto ni da acceso a nada extra.
