# Instalación de FFBE PSP

Esta guía es para jugar. Para armar los datos desde cero, mira [COMO_CONSTRUIR.md](COMO_CONSTRUIR.md).

## 1. Lo que necesitas

- **PSP-2000, PSP-3000 o PSP Go** con firmware personalizado. Recomendado: **ARK-4** (el más nuevo). También sirven
  PRO o LME. La PSP-1000 (la «gorda») tiene 32 MB y el juego no cabe.
- **Memory Stick de 16 GB o más**, formateada en FAT32 (la PSP lo hace en *Ajustes → Ajustes del sistema →
  Formatear Memory Stick*).
- O **PPSSPP** en PC o Android.
- El **EBOOT.PBP** de la página de *Releases* de este repositorio.
- La carpeta **FFBEBATTLE** con los datos del juego, que se arma en la PC con `tools/build_all.py` y tu copia de
  exvius-offline ([COMO_CONSTRUIR.md](COMO_CONSTRUIR.md)). Este repositorio no reparte los datos del juego.

## 2. Armar la carpeta

Después de correr `build_all.py` tienes una carpeta `FFBEBATTLE` con todo esto (entre otras cosas):

```
FFBEBATTLE/
  battle.dat, missions.dat, story.dat, library.dat, tutorials.dat … (tablas)
  bgm/  maps/  movies/  units_lo/  monsters/  espers/  ui/  fonts/  tuto/  library/ …
  fx/                     (opcional, ~6 GB: efectos de las habilidades)
```

Copia encima lo que trae el zip del Release (`EBOOT.PBP` y `ui/font.uif` van dentro de `FFBEBATTLE`), o tu EBOOT compilado.

## 3. Copiar a la PSP

Conecta la PSP por USB (*Conexión USB* en el XMB) o pon la Memory Stick en un lector.

```
ms0:/PSP/GAME/FFBEBATTLE/      ← la carpeta FFBEBATTLE entera, SIN fx/
ms0:/FFBEPSP/fx/               ← la carpeta fx/ (opcional)
```

- `fx/` también puede ir dentro de `FFBEBATTLE/`; el juego la busca en los dos lugares. Ponerla aparte solo
  hace más fácil copiar y actualizar lo demás.
- En la **PSP Go** la memoria interna es `ef0:` en lugar de `ms0:`.
- Copiar ~10 GB por USB tarda; un lector de tarjetas es mucho más rápido.

Abre el juego en *Juego → Memory Stick → FFBE PSP*.

## 4. PPSSPP

- Copia `FFBEBATTLE` a la carpeta `PSP/GAME/` de la memoria de PPSSPP (en Windows suele ser
  `Documentos/PPSSPP/PSP/GAME/`; en Android, `PSP/GAME/` en la carpeta que elegiste) y ábrelo desde *Juegos*.
- Ajustes recomendados: *Gráficos → Backend* Vulkan u OpenGL, resolución interna 2× o más; *Sistema →
  Fast memory* activado.

## 5. Ajustes de la PSP

- **Velocidad de la CPU**: el juego pide 333 MHz al arrancar. Si en el menú de ARK forzaste otra velocidad para
  los homebrew, déjala en *Default* o en 333/166. No la subas más que eso: si la PSP se apaga sola unos segundos
  después de abrir el juego, lo primero es revisar la velocidad de la CPU y la batería.
- Desactiva los plugins la primera vez que lo pruebes (pantalla, trucos, overclock automático).
- *Options* dentro del juego: *Background Effects* y *Battle Effects* en OFF lo hacen más fluido.

## 6. Actualizar a una versión nueva

1. Haz una copia de `save.dat` (y de `slot1.dat`… si usas ranuras), que están en `ms0:/PSP/GAME/FFBEBATTLE/`.
2. Reemplaza el `EBOOT.PBP` y los archivos que diga la nota del Release.
3. Tu partida se queda donde está.

## 7. Si algo falla

| Qué pasa | Qué hacer |
|---|---|
| Error 80010002 o similar al abrirlo | Revisa que la ruta sea exactamente `ms0:/PSP/GAME/FFBEBATTLE/EBOOT.PBP`. El juego va como homebrew (no como ISO) en la PSP real. |
| La PSP se apaga sola unos segundos después de abrirlo | Pon la CPU en *Default* o 333/166 en el menú de ARK, quita los plugins y carga la batería. Si sigue, usa el EBOOT de diagnóstico del Release (`diagnostico/EBOOT.PBP`): apunta en `log.txt` cada paso del arranque; mándalo en un Issue. |
| Se cierra al arrancar o falta texto, iconos o música | Falta parte de la carpeta: vuelve a copiar `FFBEBATTLE` completa. |
| *Guides* o *Help* vacíos | Faltan `library.dat` + `library/` o `tutorials.dat` + `tuto/`. |
| Una pantalla no carga o se queda trabada | Mantén **L + R + SELECT** ahí, toma foto de los números de arriba y manda `log.txt` (de la carpeta del juego) en un Issue. |
| El sonido truena | Cierra plugins y revisa que la CPU no esté forzada a menos de 333 MHz. |
| Partida dañada | El juego guarda la anterior en `save.bak`: en *Options → Save Data → Backup* puedes cargarla. |

Para reportar: *Issues → New issue → Reporte de falla*.
