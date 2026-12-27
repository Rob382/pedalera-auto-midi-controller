# Hyper8 — Pedalera-auto-midi-controller (BETA)

Proyecto de hardware y firmware para modificar un pedal looper de guitarra agregando una botonera programable (Arduino Nano) que automatiza secuencias de pulsaciones y que también funciona como controlador MIDI por USB.

El firmware conserva los dos modos en el mismo sketch:

- **Modo MIDI:** es el modo inicial al encender; convierte los 8 botones en 8 comandos MIDI configurables por plantilla, para usar la pedalera como controlador desde una laptop mediante Hairless MIDI + loopMIDI.
- **Modo pedalera:** controla las salidas de los CD4066 que simulan las pulsaciones del looper, con sincronización a metrónomo y 40 bancos de configuraciones guardadas en EEPROM.

## Modos de uso

### Modo MIDI

- **Es el modo inicial al encender.**
- **Plantillas 1 a 6:** el display TM1637 muestra `CH 1`…`CH 6` (letras `C`, `H`, tercer dígito en blanco y el número de plantilla). Cada plantilla envía por su mismo canal MIDI (plantilla 1 → canal 1, …, plantilla 6 → canal 6).
- **Plantillas S8:** los slots 7 y 8 son plantillas para el plugin modificado `super8_fb` y **ambas envían por el canal MIDI 1**:
  - **Slot 7 (`S8 2`)**: loops 5, 6, 7 y 8.
  - **Slot 8 (`S8 1`)**: loops 1, 2, 3 y 4.
  - El display alterna cada 500 ms entre `S8_1` / `S8_2` (según la plantilla activa) y `LoPx`, donde `x` es el loop realmente seleccionado en Super8 (1 a 8). Si no hay ninguna pista seleccionada muestra `LoP-`. El loop mostrado en `LoPx` es el que informa Super8 por feedback, aunque no pertenezca a la plantilla activa.
- **Pasar a modo pedalera:** mantener **SW5 + SW6** durante 1.5 s. Al cumplirse ese tiempo, los LEDs de **D2** y **D13** parpadean juntos de forma indefinida hasta que se sueltan ambos botones; recién entonces se cambia de modo y se muestra el track actual (`TR0x`, por ejemplo `TR00`).
- Mientras se mantiene la pareja SW5 + SW6 para cambiar de modo, no se envían mensajes MIDI de esos dos botones.
- **Menú MIDI:** mantener pulsado **ALT** durante 1.5 s.
- **Cambiar de plantilla:** pulsar **ALT** y luego **SW1…SW8** para seleccionar la plantilla 1…8 (sin enviar MIDI).

#### Mapa por defecto de las plantillas S8 (canal MIDI 1)

Los valores por defecto se cargan en la EEPROM al pasar al mapa v4 y se pueden editar manualmente desde el menú MIDI. Todas las acciones son `NOTE` (velocidad 94). En SW2–SW8 la pulsación corta se envía al soltar antes de 600 ms (Note On + Note Off); la larga se envía al alcanzar los 600 ms mantenidos y su Note Off al soltar.

| Botón | Nota corta `S8 1` / `S8 2` | Acción corta | Nota larga (≥ 600 ms) `S8 1` / `S8 2` | Acción larga |
|---|---|---|---|---|
| SW1 | 60 / 60 | rec/overdub selected | — | — |
| SW2 | 66 / 70 | sel loop 1 / sel loop 5 | 74 / 78 | undo/redo loop 1 / loop 5 |
| SW3 | 67 / 71 | sel loop 2 / sel loop 6 | 75 / 79 | undo/redo loop 2 / loop 6 |
| SW4 | 58 / 58 | toggle `latch bar` / `latch loop` | 63 / 63 | clear selected |
| SW5 | 61 / 61 | play/stop selected | 59 / 59 | play-reset selected |
| SW6 | 68 / 72 | sel loop 3 / sel loop 7 | 76 / 80 | undo/redo loop 3 / loop 7 |
| SW7 | 69 / 73 | sel loop 4 / sel loop 8 | 77 / 81 | undo/redo loop 4 / loop 8 |
| SW8 | 64 / 64 | play all | 65 / 65 | kill |

- **Pulsación corta / larga por botón en S8:**
  - **SW2, SW3, SW6, SW7 (sel de cada loop):** corta = `sel` de ese loop; larga = `undo/redo` de esa pista. La primera pulsación larga deshace el último cambio; las siguientes alternan entre deshacer y rehacer. La nota larga es `nota_corta + 8` (66…69 → 74…77 en `S8 1`; 70…73 → 78…81 en `S8 2`).
  - **SW4:** corta = toggle `latch bar`/`latch loop` (58); larga = `clear selected` (63). `double` (62) y `halve` (55) siguen disponibles en el JSFX y por MIDI/UI, pero ya no están asignados a SW4 en las plantillas S8 (en la EEPROM v3 anterior SW4 era 62 y la migración a v4 lo cambia a 58 si conservaba el valor por defecto).
  - **SW5:** corta = `play/stop selected` (61); larga = `play-reset selected` (59), `nota_corta - 2`.
  - **SW8:** corta = `play all` (64); larga = `kill` (65), `nota_corta + 1`.
- `sel` conserva el comportamiento original de Super8: pulsar la pista ya seleccionada la deselecciona (queda ninguna seleccionada y `LoP-`). Sin pista seleccionada, `rec/overdub selected`, `play/stop selected`, `play-reset selected` y `clear selected` no hacen nada. `play-reset selected` tampoco hace nada si la pista seleccionada no tiene un loop terminado. La pulsación larga en un `sel` no cambia la selección: deshace o rehace esa pista si es la que tiene el último respaldo.
- `clear selected` borra solo la pista seleccionada (deja las demás y la longitud global); si era el único loop con contenido, reinicia longitud y posición.
- **Undo/redo:** antes de un overdub sobre una pista con contenido o de un `clear selected`, `super8_fb` guarda una copia de esa pista. La pulsación larga en el `sel` de esa pista restaura la copia y guarda el estado actual como nuevo respaldo: la siguiente pulsación larga rehace el cambio, y así alterna indefinidamente mientras el respaldo siga siendo de esa pista. Es de **un nivel global**: el siguiente overdub o `clear selected` sobre una pista con contenido (en cualquier pista) reemplaza el respaldo anterior y reinicia el ciclo undo/redo para ese nuevo cambio.
  - Cambiar de pista seleccionada, pulsar `sel`, play/stop, `double`/`halve`, etc. **no** reemplaza el respaldo: la pulsación larga en el `sel` de la pista respaldada lo deshace/rehace; en el `sel` de otra pista no hace nada y el respaldo sigue disponible. Si cambia la longitud del loop con `double`/`halve`, el respaldo se adapta (se repite o recorta) al deshacer/rehacer.
  - Grabar un loop nuevo desde vacío en otra pista **no** reemplaza el respaldo (no es sobre pista con contenido); un `clear selected` sobre una pista vacía tampoco. `kill`/reset invalida el respaldo, y cargar un archivo en la pista respaldada también.
  - Para reservar el buffer extra de undo/redo, la duración máxima por pista se reduce ~11 % (ver [Memoria y duración máxima](#memoria-y-duración-máxima)).
- Si se cambian notas desde el menú MIDI, hay que cambiar también el mapeo de controles en `super8_fb` (clic derecho en cada control del plugin) para que coincidan. Si se cambia la nota de `sel`, el undo largo sigue siendo esa nota + 8 (el plugin lo calcula como `note3 + 8`). La larga de SW4 es fija en 63 (`clear selected`) y la de SW5 es `nota_corta - 2` (59 por defecto, `play-reset selected`); si se cambia la nota corta de SW8 o SW5, la larga sigue siendo `+1` o `-2` respectivamente. Todo el reordenamiento de estas notas (63/59/55) se hace solo en el JSFX: no hace falta flashear el Nano.
- Las plantillas S8 tienen prioridad sobre el comportamiento genérico de `command`: con `command = NOTE`, SW2–SW8 usan corto/largo; si se cambia el comando a `CC` o `Toggle CC`, se comportan como botones MIDI normales.
- La acción original `rec/play selected` se conserva en `super8_fb`, pero por defecto queda sin nota asignada (`OFF`).

#### Configurar un botón MIDI (nota/CC y función)

Cada botón de cada plantilla guarda dos valores en EEPROM:

- **Valor (`note`):** número de nota o de CC (para MIDI debe quedar en `0…127`).
- **Función (`command`):** `0` = `NOTE`, `1` = `CC`, `2` = `Toggle CC` (`TOGG`).

En una EEPROM nueva o migrada desde una EEPROM virgen, los slots 1…6 pueden quedar en `255` (`0xFF`) y sus botones no envían nada (`command = 255` no coincide con ninguna función). Los slots 7 y 8 (`S8 2` y `S8 1`) ya traen los valores por defecto de la tabla anterior.

Pasos para editar el valor de un botón (por ejemplo una nota):

1. En modo MIDI, mantener **ALT** durante 1.5 s para entrar al menú MIDI (`MIDI` → `COFG` → `BUT1`…).
2. Elegir el botón con **SW4** (subir) o **SW8** (bajar).
3. Pulsar **ALT** para entrar a editar el valor numérico.
4. El cursor empieza en las unidades (parpadeando). Cambiar el dígito con **SW4** (+) o **SW8** (-). Pasar de dígito con **SW3** (unidades → decenas → centenas).
5. Pulsar **ALT** para guardar el valor. Se pasa a la pantalla `FUNC`.
6. En `FUNC`, elegir con **SW4** / **SW8**:
   - `NOTE`
   - `CC`
   - `TOGG`
   Si el botón venía con `command = 255`, la pantalla puede quedar vacía hasta pulsar **SW4** o **SW8** para seleccionar una función.
7. Pulsar **ALT** para guardar la función. Vuelve a `BUT1`… para editar otro botón.
8. Salir del menú con **SW7** (`PLAY` y luego la pantalla de la plantilla, `CH n`, `S8_x`/`LoPx`).

Notas:

- El menú se aplica a la plantilla activa (el índice de plantilla es independiente del canal en los slots 7 y 8).
- Usar valores `0…127` para nota/CC. El menú actual permite hasta `255`; validar ese rango sigue como pendiente.
- Para `CC` y `Toggle CC`, el número editado es el número de controlador CC.
- Los cambios se guardan con `EEPROM.update()`: solo se escribe la EEPROM cuando el valor cambia.
- Mientras el menú MIDI está activo no se envían mensajes MIDI de los botones.

#### Diagnóstico: no llega MIDI a Hairless / loopMIDI / Reaper

- En Hairless activar **Debug MIDI messages**; al pulsar un botón configurado deben aparecer `Note On/Off` o `Control Change`.
- Si Hairless no muestra nada y loopMIDI sigue con **Total data = 0**:
  - Verifica que el display esté en `CH 1`…`CH 8`, `S8_x` o `LoPx` y que `ALT` esté apagado (si `ALT` está activo, los botones cambian de plantilla en vez de enviar MIDI).
  - Revisa que el botón tenga una función `FUNC` válida configurada en la EEPROM.
  - Cierra el Monitor Serie de Arduino y cualquier programa que esté usando el COM del Nano.
  - Confirma que Hairless use el puerto COM correcto a **115200** baudios.
- En Reaper, el puerto de loopMIDI debe estar habilitado como **MIDI Input** y la pista debe tener seleccionada esa entrada MIDI con **Monitor input** activo.

### Modo pedalera

- Normalmente el display TM1637 muestra en qué track está: `TR0x` (por ejemplo `TR00`, `TR01`, …), además de mensajes de función cuando corresponde.
- **Volver a modo MIDI:** mantener pulsados **SW5 + SW6** durante 1.5 s. Los LEDs de **D2** y **D13** parpadean juntos hasta que se sueltan ambos botones; recién entonces se muestra `MIDI` y luego la pantalla de la plantilla activa (`CH n`, `S8_x`/`LoPx`).
- **Menú de configuración de pedalera:** mantener pulsados **SW1 + SW2** durante 1.5 s.
- Los 40 bancos de pedalera de la EEPROM y el uso de LEDs en modo pedalera se mantienen sin cambios.

## Mapa de pines

| Elemento | Pin Arduino Nano | Notas |
|---|---|---|
| Display TM1637 CLK | **D6** | |
| Display TM1637 DIO | **D5** | |
| SW1 | **D11** | Botón |
| SW2 | **D17 / A3** | Botón |
| SW3 | **D3** | Botón |
| SW4 | **D19 / A5** | Botón |
| SW5 | **D8** | Botón |
| SW6 | **D7** | Botón |
| SW7 | **D4** | Botón |
| SW8 | **D18 / A4** | Botón |
| ALT | **A6** | Entrada analógica; activo con valor `> 500` |
| SYNC (metrónomo) | **A7** | Entrada analógica; activo con valor `>= 50` |
| LED D2 | **D2** | Pedalera: LED ALT. Modo MIDI: LED amarillo de grabación (rec/overdub) |
| LED D13 | **D13** | Pedalera: LED SYNC / clic integrado. Modo MIDI: LED verde de reproducción |
| LED ALL / syncall | **D12** | Salida digital (modo pedalera) |
| CD4066 Play/Rec (`sw1ctrl`) | **D9** | Salida digital |
| CD4066 Stop (`sw2ctrl`) | **D10** | Salida digital |
| CD4066 Undo (`sw3ctrl`) | **D14 / A0** | Salida digital |
| CD4066 Prev/Abajo (`sw4ctrl`) | **D16 / A2** | Salida digital |
| CD4066 Next/Arriba (`sw5ctrl`) | **D15 / A1** | Salida digital |

Los botones se leen como `INPUT` y activos en **HIGH**, igual que en el firmware original.

## Super8 FB en REAPER

El Super8 original de Cockos **no se modifica**. La copia adaptada para pedalera se instala en:

`%APPDATA%\REAPER\Effects\loopsamplers\super8_fb`

También se guarda una copia versionada en `reaper/super8_fb` del repositorio. Conserva la cabecera y los avisos LGPL v2+ de Cockos.

Cambios respecto de Super8 original:

- Acciones globales nuevas:
  - `rec/overdub selected` (nota por defecto **60**): envía `rec/overdub` (`note1`) a la pista seleccionada.
  - `play/stop selected` (nota por defecto **61**): envía `play/stop` (`note2`) a la pista seleccionada.
  - `play-reset selected` (nota por defecto **59**): reinicia el origen de **todos** los loops al instante actual (todos quedan en posición 0, aunque tengan largos distintos) y arranca o reinicia solo el loop seleccionado, sin hacer stop. Si el loop ya está en play, lo reinicia en el nuevo punto; si está detenido, lo arranca. En `sync` reancla el ciclo de `latch bar` y el `vclick` a ese instante; la vuelta de la región/time selection posterior conserva ese ancla (no reinicia el conteo) hasta un seek/cambio de cursor con posterior play o hasta otro `play-reset`. Respeta latch (en `latch bar` espera la próxima frontera `bars: xN`; en `latch loop`, la vuelta de la pista) y no limpia la cola de latch pendiente. `play all` no cambia.
  - `clear selected` (nota por defecto **63**): borra solo la pista seleccionada. Si hay contenido en esa pista, antes guarda copia para poder deshacerlo.
- Undo/redo por pista (nota por defecto **note3 + 8**, es decir 74…81): alterna entre el estado actual y el anterior del último overdub o `clear selected` de esa pista; cada pulsación larga intercambia ambos estados (deshacer/rehacer). Usa un único buffer de respaldo global (un nivel): se reemplaza con el siguiente overdub o clear en cualquier pista. Reduce ~11 % la duración máxima por pista.
- Notas por defecto orientadas a la pedalera (el firmware v4 ya envía SW4 larga=63 y SW5 larga=59; no requiere reflasheo):
  - Globales: kill **65**, halve **55**, double **62**, play all **64**, rec/overdub selected **60**, play/stop selected **61**, clear selected **63**, play-reset selected **59**.
  - Selección de pista (`note3`): pistas 1…8 → notas **66…73**. Así `S8 1` usa 66…69 (loops 1–4) y `S8 2` usa 70…73 (loops 5–8). El undo/redo de cada pista se dispara con `note3 + 8` (74…81).
  - Se mantiene `rec/play selected` original; queda en `OFF` por defecto.
  - Configuraciones guardadas de versiones anteriores (sin `play-reset`): al cargarlas se migra el mapeo por defecto anterior (`halve` 63 → 55, `clear selected` 59 → 63) y `play-reset selected` toma 59; los valores personalizados se respetan.
- Feedback CC por **canal MIDI 16** (status `0xBF`) hacia el Nano, emitido solo cuando cambia el estado:
  - **CC 100:** pista seleccionada; `0` = ninguna, `1…8` = pista.
  - **CC 101:** estado; `0` = parada vacía, `1` = parada con contenido, `2` = reproduciendo, `3` = grabación inicial en pista vacía (primera pasada, fije o no la longitud), `4` = overdub (grabar sobre una pista que ya tiene contenido).
- UI compacta con fuente Arial 16 (`@gfx 630 620`): barra superior en dos filas (24 px cada una), barra de posición en `y=48`, cajas de parámetros de 38×40 px, loops 4 columnas × 2 filas y 15 botones globales de colores en 8 columnas × 2 filas (90 px de alto), incluidos `clear selected` y `play-reset sel`. El logo de la UI dice **Hyper8** y el plugin aparece en REAPER como **Hyper8 synchronized looper mod**. El botón `latch bar`/`latch loop` ocupa el doble de ancho que los demás (último lugar de la segunda fila) y cambia de color según el modo (magenta en `bar`, verde azulado en `loop`).
- Modos de latch en la segunda fila de la barra superior:
  - **`latch all`**: latch clásico; encola todos los Note On hasta el siguiente ciclo del loop.
  - **`latch sel`**: latch selectivo; solo encola hasta el siguiente ciclo las acciones de transporte (`rec/overdub selected`, `play/stop selected`, `play-reset selected`, `rec/play selected`, notas directas `note1`/`note2` de cada pista, `play all`/stop all y `half`/`double`). La selección (`sel`), reverse, `kill`, `clear selected` y `undo/redo` son inmediatos. La selección se refleja al instante en la UI, en `LoPx`/`LoP-` y en los LEDs del Nano.
  - Son modos excluyentes: activar uno apaga el otro. Se guardan en la configuración del plugin.
  - En `latch sel`, la pista destino de `rec/overdub selected`, `play/stop selected`, `play-reset selected` y `rec/play selected` se resuelve en el momento de pulsar (no al llegar el latch), así que se puede hacer `sel` + acción para varios loops antes del siguiente compás y ejecutarlos todos juntos. Si la pista seleccionada no tiene loop, `play-reset selected` no se encola ni hace nada.
  - Los loops con una acción encolada muestran un **recuadro amarillo parpadeante** hasta que se ejecuta en el siguiente compás. Para `play all`/stop all y `half`/`double` encolados se marcan los loops con contenido. Al llegar el latch se ejecutan las acciones y el recuadro vuelve a la normalidad.

### Hyper8 synchronized looper mod (antes Super8 FB TL: largo independiente por pista)

Copia en `reaper/Hyper8 synchronized looper mod` (instalar como `%APPDATA%\REAPER\Effects\loopsamplers\Hyper8 synchronized looper mod`; en REAPER aparece como **Hyper8 synchronized looper mod**). Mantiene el resto del comportamiento de `super8_fb` y añade:

- **Largo de loop independiente por pista.** Cada pista tiene su propia longitud y origen sobre una fase global continua; en `sync` la primera grabación de cada pista se cuantiza a compases del proyecto. `length` (click cnt) solo afecta al click/vclick y ya no obliga al largo de los loops. Con `sync: off` el largo sigue siendo libre.
- **`latch: bar` / `latch: loop`** en la segunda fila de la barra superior (toggles de configuración por nota MIDI en el JSFX: **56** = `latch sel`, **57** = alcance de `half`/`double`, **58** = `latch bar`/`latch loop`). El botón de colores equivalente ocupa dos columnas y cambia de color según el modo (magenta en `latch bar`, verde azulado en `latch loop`). En las plantillas S8 del Nano, la pulsación corta de **SW4** envía la nota **58** y la larga envía **63**, que en el JSFX corresponde a `clear selected` (la larga de **SW5** envía **59** = `play-reset selected`):
  - `latch: bar` en `sync` ejecuta las acciones encoladas en la siguiente frontera de compás, contando desde el inicio de la región/time selection que REAPER repite (o desde donde arrancó la reproducción si todavía no hubo ninguna vuelta), cada `N` compases según `bars: xN`.
  - `latch: loop` en `sync` ejecuta cada acción a la vuelta completa de su pista; las acciones globales (`play all`, `half`/`double` con alcance `all`, pistas sin loop) esperan a que todas las pistas con loop den una vuelta. La primera grabación (cuando aún no hay ningún loop) espera al siguiente compás igual que `latch: bar`, tanto al iniciar como al cerrar.
  - `sync: off` mantiene el latch por vuelta del loop más largo.
  - Por defecto, al agregar el FX de nuevo, `latch` arranca en `bar` (`cfgp_latchbar=1`); los modos y el multiplicador se guardan en la configuración del plugin.
- **Multiplicador de `latch bar` (`bars: xN`):** botón en la segunda fila de la barra superior (solo UI, sin MIDI por ahora). Se ajusta manteniendo pulsado el botón y arrastrando hacia arriba/abajo (igual que `length`/`click cnt`) por todos los enteros `1…16` (incluye 3, 5, 7, etc.); el latch bar y la frontera de compás pasan a cada `N` compases. Se guarda en la configuración del plugin. No afecta al largo de los loops.
- **Cuenta de compases anclada a la región/time selection:** el ciclo de `bars: xN` no cuenta desde el inicio del proyecto sino desde el inicio de la región/time selection que REAPER repite (con *Loop points linked to time selection* o repitiendo la región). El JSFX no puede leer directamente la selección de tiempo de REAPER, así que fija el ancla al detectar la vuelta de la reproducción (el salto al inicio de la región) y, si arrancás la reproducción desde el inicio de la pieza, ya queda alineada desde la primera pasada; si arrancás en medio de la región, la primera pasada cuenta desde ese punto y se reancla al volver al inicio. La vuelta de la región/time selection también es frontera de ciclo aunque el largo de la pieza no sea múltiplo de `N`. Para usar varias piezas en un mismo proyecto: una región por pieza, activar el ciclo sobre esa región y arrancar la reproducción desde su inicio.
- **`play-reset selected` (nota por defecto 59, pulsación larga de SW5):** reinicia el origen de todos los loops al instante actual (todos en posición 0, aunque tengan largos distintos) y arranca o reinicia solo el loop seleccionado, sin stop. Respeta latch (`latch bar`: espera la próxima frontera `bars: xN`; `latch loop`: lógica de vueltas de la pista), reancla el ciclo de `bars: xN` y el `vclick` a ese instante y **no limpia la cola de latch pendiente**. Si no hay pista seleccionada o no tiene loop terminado, no hace nada. `play all` no cambia.
- **Ancla tras `play-reset`:** mientras esté activa, la vuelta de la región/time selection ya no reancla el ciclo ni fuerza los colores de región: desplaza el ancla hacia atrás el largo de la región para conservar la continuidad de `beat_position - ancla` y del `vclick`, de modo que las fronteras de `bars: xN` siguen cada `N` compases desde el `play-reset`. Se conserva al pausar y reanudar en el mismo punto; se desactiva con un seek, con movimiento del cursor estando detenido y posterior play, o se reemplaza con otro `play-reset`. Antes del primer `play-reset` la región sigue comportándose como ancla y frontera.
- **Colores del `vclick`:** con `vclick` activo, el primer número del ciclo de latch se muestra en **rojo** y el último en **amarillo**. En `latch bar` con `bars: xN`, el número previo a la ejecución del latch queda amarillo y el primero tras ella rojo (incluida la vuelta de la región/time selection); en `latch loop` (o `sync: off`) se marcan el primero y el último de la vuelta del loop de referencia. El `vclick` permanece visible durante el silencio (transporte o pistas paradas) mientras exista al menos un loop terminado, y al ejecutarse `play-reset` reinicia en 1 (rojo).
- **`half`/`double` y `x-fade`:** se aplican a la pista seleccionada o a todas según el toggle (nota 57); en latch esperan a la vuelta de la pista o de todas las pistas con loop. `sync: off` y el resto de acciones (`sel`, reverse, `clear`, `undo/redo`, `kill`) mantienen el comportamiento de `super8_fb`.

### Memoria y duración máxima

`super8_fb` reserva 8 buffers de pista más 1 buffer de respaldo para undo/redo; por eso la duración máxima por loop es ~11 % menor que en el Super8 original. El tamaño se elige en la configuración del plugin (`config: maxmem`: 64, 128, 256, 512 o 1024 MB; por defecto **256 MB**). A 44,1 kHz y 8 pistas:

| Memoria | Muestras máx. del loop | Duración máx. por loop/pista | 8 pistas llenas | 16 compases 4/4 caben desde |
|---:|---:|---:|---:|---:|
| 64 MB | 930.360 | 0:21,1 | ~2:49 | 182 BPM |
| 128 MB | 1.862.428 | 0:42,2 | ~5:38 | 91 BPM |
| **256 MB** | **3.726.563** | **1:24,5** | **~11:16** | **45,4 BPM** |
| 512 MB | 7.454.833 | 2:49,0 | ~22:32 | 22,7 BPM |
| 1024 MB | 14.911.374 | 5:38,1 | ~45:04 | 11,4 BPM |

- **La memoria no afecta a la latencia:** `maxmem` solo reserva RAM para los buffers; el procesado de audio y MIDI es el mismo y no añade retardo. La contrapartida de subirlo es que el plugin ocupa más RAM (≈256 MB con el valor por defecto).
- La duración máxima es solo un **tope**: la duración real del loop la fijan la primera grabación o la sincronización (`sync`/click count). Para loops de 8–16 compases en 4/4, 256 MB cubre 16 compases hasta ~45 BPM; 128 MB hasta ~91 BPM; 64 MB hasta ~182 BPM. 512 MB o 1 GB solo hacen falta para loops muy lentos o muy largos.
- Fórmula en 4/4: 16 compases duran `3840 / BPM` segundos; 8 compases, `1920 / BPM` segundos.

> Los valores por defecto se aplican a instancias nuevas de `super8_fb`. Si un proyecto ya tenía guardado el estado del plugin (Super8 guarda el mapeo en el proyecto), hay que reemplazar el FX por una instancia nueva de `super8_fb` o ajustar las notas con clic derecho. El plugin `super8` original no se reemplaza automáticamente.

### Puesta en marcha completa (loopMIDI + Hairless MIDI + REAPER)

Esta es la configuración completa para que funcionen tanto el control de la pedalera hacia REAPER como el feedback de REAPER hacia el Nano. Los nombres usados son `pedalera` (ida) y `pedalera-return` (retorno); si se usan otros nombres, deben coincidir en todos los programas.

#### 1. loopMIDI: dos puertos virtuales

En loopMIDI crear dos puertos (botón `+`):

- **`pedalera`**: ida, Nano → REAPER.
- **`pedalera-return`**: retorno, REAPER → Nano.

Dejar loopMIDI abierto mientras se usa. En `My loopback MIDI ports` deben aparecer los dos.

#### 2. Hairless MIDI<->Serial Bridge

Conectar el Nano por USB y abrir Hairless:

- **Serial port:** el COM del Nano, por ejemplo `USB-SERIAL CH340 (COM3)`.
- **Serial <-> MIDI Bridge On:** marcado.
- **MIDI Out** (serial → MIDI, ida): `pedalera`.
- **MIDI In** (MIDI → serial, retorno): `pedalera-return`.
- **Debug MIDI messages:** opcional, para ver las notas que llegan del Nano. Con los botones de la pedalera deben aparecer `Note On`/`Note Off` del canal 1.
- Si `pedalera-return` no aparece en la lista de **MIDI In**, cerrar y volver a abrir Hairless después de crearlo en loopMIDI.
- Para cargar firmware nuevo al Nano hay que cerrar Hairless antes de `arduino-cli upload` (Hairless mantiene ocupado el COM3) y volver a abrirlo después. loopMIDI y REAPER pueden quedar abiertos.

#### 3. REAPER: dispositivos MIDI

En `Options → Preferences → Audio → MIDI Devices`:

- **MIDI Inputs:**
  - `pedalera`: habilitado (por ejemplo `Enabled` o `Enabled+Control`). Es el que trae las notas de la pedalera a REAPER.
  - `pedalera-return`: **no** habilitarlo como input, para que el feedback no vuelva a entrar a REAPER y no se realimente.
- **MIDI Outputs:**
  - `pedalera-return`: doble clic o clic derecho → `Configure MIDI Output` → marcar **Enable output to this device** → `OK` → `Apply` → `OK`.
  - `pedalera`: no hace falta habilitarlo como output; el Nano ya envía por Hairless.
- Si alguno de los dos puertos no aparece en la lista, cerrar y volver a abrir REAPER después de crearlo en loopMIDI (REAPER enumera los puertos MIDI al arrancar).

#### 4. REAPER: pista de Super8 FB

1. **Elegir el plugin correcto:** en la cadena de FX de la pista, `Add FX` → buscar `super` → seleccionar **`JS: Super8 FB - Super8 con feedback para pedalera (basado en Super8 de Cockos)`**.
   - **No** usar `JS: Super8 MIDI-controlled synchronized looper (Cockos)`: el original funciona para los botones si coinciden las notas, pero no envía el feedback, así que no actualiza LEDs ni `LoPx`.
   - Si `Super8 FB` no aparece, cerrar y volver a abrir REAPER (o reescanear los JSFX) para que lea `%APPDATA%\REAPER\Effects\loopsamplers\super8_fb`.
   - Si el proyecto ya tenía un Super8 cargado, conviene quitar el FX viejo y agregar una instancia nueva de `Super8 FB` para que tome las notas por defecto y el código de feedback actualizado.
2. **Entrada MIDI de la pista:** en el selector de entrada de la pista elegir **MIDI → All MIDI Inputs → All Channels** (en REAPER puede mostrarse como `MIDI: All => All chan`). Así acepta las notas de la pedalera por `pedalera` (canal 1) y también el feedback si por error entra por otro lado; el plugin filtra lo que corresponde.
3. **Monitorización:** activar el botón de **Record Monitoring** (altavoz) y armar la pista, o dejar el transporte reproduciendo, para que el JSFX procese audio/MIDI y ejecute `@block` (que es donde se envían los CC de feedback).
4. **Entrada de audio del instrumento:** el audio de la guitarra debe llegar a esta pista según el enrutado que ya uses (entrada de audio de la pista o envío desde otra pista). El plugin procesa ese audio y los loops quedan en la pista (o se enrutan a `Master/Parent Send` como de costumbre).
5. **Enrutar el feedback:** en la pista, botón **ROUTE** → **MIDI Hardware Output** → seleccionar **`pedalera-return`**, y dejar **Send to original channels**.
   - No cambiar ese desplegable por un canal fijo: el feedback sale por el **canal 16** (`status 0xBF`) y el Nano lo escucha en ese canal. Si se reenvía como canal 1, el Nano no lo reconoce.
   - Los mensajes de notas que Super8 reenvía por la salida MIDI también llegarán a `pedalera-return`, pero el firmware del Nano ignora todo lo que no sea CC 100/101 del canal 16.
6. **Plantilla/instancia:** usar la instancia de `Super8 FB` acorde a la plantilla activa de la pedalera (`S8 1` = loops 1–4, `S8 2` = loops 5–8); las dos plantillas del Nano envían por el canal MIDI 1.

#### 5. Comprobación rápida

- En loopMIDI, el contador **Total data** de `pedalera` debe subir al pulsar botones en la pedalera.
- En loopMIDI, el contador de `pedalera-return` debe subir al cargar `Super8 FB` (envía dos CC iniciales) y al seleccionar/reproducir/grabar loops.
- En el Nano, el display debe alternar `S8_x` con `LoPx`/`LoP-` y los LEDs deben responder según la tabla de estado. Si `pedalera-return` sigue en 0, revisar en este orden: que el FX sea `Super8 FB`, que `pedalera-return` tenga habilitada la salida en Preferences → MIDI Devices, y que la pista tenga `MIDI Hardware Output = pedalera-return`.
- Si `pedalera-return` aumenta pero el display sigue en `LoP-`, revisar que Hairless tenga `MIDI In = pedalera-return`, que el Nano esté en modo MIDI con el firmware actualizado y que el feedback salga por el canal 16.

## Feedback hacia la Nano, display y LEDs en modo MIDI

`super8_fb` envía por canal 16 los CC 100 (pista) y 101 (estado) cuando alguno cambia. El firmware los lee por Serial (Hairless In) y actualiza:

| Pista seleccionada | Estado | LED verde D13 (play) | LED amarillo D2 (rec) |
|---|---|---|---|
| Ninguna | — | apagado | apagado |
| Seleccionada | Parada vacía | apagado | apagado |
| Seleccionada | Parada con contenido | parpadea solo | apagado |
| Seleccionada | Reproduciendo | fijo encendido | apagado |
| Seleccionada | Grabación inicial en pista vacía (primera pasada) | apagado | parpadea solo |
| Seleccionada | Overdub (pista con contenido) | parpadea | parpadea |

- En modo MIDI el LED `D2` **no** se usa como indicador de ALT; ALT se ve en el display (`ALT` / `NAL`).
- En modo pedalera los LEDs y los bancos de pedalera quedan con el comportamiento anterior.
- Display: en plantillas S8 alterna `S8_x` y `LoPx`/`LoP-` cada 500 ms. En slots 1…6 muestra `CH n`.

## EEPROM (mapa v4)

La EEPROM del ATmega328P tiene 1024 bytes. El mapa actual separa los bancos de pedalera de la configuración MIDI:

| Direcciones | Uso |
|---|---|
| `0…799` | 40 bancos de pedalera × 20 bytes (10 decenas + 10 unidades por banco). **No se tocan.** |
| `800…863` | `note[8][8]` — valores de nota/CC de MIDI |
| `864…927` | `command[8][8]` — tipo de comando MIDI (`0` NOTE, `1` CC, `2` Toggle CC) |
| `928…999` | Libre |
| `1000…1002` | Marca de mapa (`'P'`, `'M'`) y versión (`4`) |
| `1003…1023` | Libre |

### Plantillas MIDI y migración automática

| Slot / plantilla | Índice `note[][]` / `command[][]` | Envío MIDI | Uso |
|---|---|---|---|
| 1…6 | 0…5 | Canales 1…6 | Botones MIDI genéricos |
| 7 | 6 | Canal 1 | `S8 2` (loops 5…8) |
| 8 | 7 | Canal 1 | `S8 1` (loops 1…4) |

- **EEPROM con mapa v1 o virgen:** al arrancar, `eepromInit()` copia los 64 bytes de notas y 64 de comandos desde las direcciones antiguas (`621…684` y `685…748`) a las nuevas (`800…927`), aplica los valores por defecto de los slots 7 y 8 (incluido SW4 = 58) y escribe la marca/versión al final.
- **EEPROM con mapa v2:** conserva los slots 1…6, aplica los valores por defecto de los slots 7 y 8 y actualiza la versión a 4.
- **EEPROM con mapa v3:** conserva todo; solo cambia SW4 de `S8 1`/`S8 2` de 62 (`double`, NOTE) a 58 (toggle `latch bar`/`latch loop`) si todavía tenía ese valor por defecto, y actualiza la versión a 4. Si SW4 tenía otra nota personalizada, no se pisa.
- **EEPROM con mapa v4:** no escribe nada al arrancar.
- Los bancos de pedalera (`0…799`) nunca se mueven ni se modifican en la migración.
- Las direcciones antiguas no se borran; dejan de usarse al quedar activo el mapa v4.
- Los datos que ya se hubieran corrompido en los bancos 31…37 por el solapamiento de versiones anteriores no se pueden reconstruir.

### Cuidado de la EEPROM (ciclos de escritura)

La EEPROM del ATmega328P tiene una vida limitada de escrituras, así que el firmware evita escribir innecesariamente:

- **Arranque normal:** `eepromInit()` solo hace `EEPROM.read()` de la marca y la versión; si el mapa v4 ya está inicializado, no escribe nada. `loadMidiConfig()` solo lee `note[][]` y `command[][]`.
- **Migración v1/v2/v3 → v4:** es la única escritura automática de arranque y ocurre una sola vez. Usa `EEPROM.update()` (no `EEPROM.write()`), que solo escribe el byte cuando el valor nuevo es distinto del actual.
- **Guardado desde los menús:** los cambios de bancos de pedalera y de configuración MIDI usan `EEPROM.update()`; nunca `EEPROM.write()`.
- **Grabar firmware nuevo por USB no borra la EEPROM:** al volver a arrancar, la marca v4 sigue allí y no se repite la migración ni se escriben valores por defecto. Aun así, conviene respaldar la EEPROM antes de reprogramar.
- Regla para futuros cambios: leer primero y usar `EEPROM.update()` en lugar de `EEPROM.write()`; si un dato ya está en EEPROM, no reescribirlo en cada arranque.

## MIDI por USB con laptop

El Nano no tiene USB-MIDI nativo; usa su conversor USB-serial. El firmware trabaja con **Hairless MIDI<->Serial Bridge** a **115200 baudios**:

1. Conectar el Nano por USB e instalar el driver del chip USB-serial (CH340/CH341 o FTDI según la placa).
2. Abrir Hairless MIDI y seleccionar el puerto COM del Nano a **115200 baudios**.
3. Configurar los puertos virtuales de loopMIDI (`pedalera` y `pedalera-return`) según el enrutado de arriba.
4. En la pedalera, entrar a modo MIDI y probar los botones.

> Nota: el sketch llama a `MIDI.begin(MIDI_CHANNEL_OFF)` y después a `Serial.begin(115200)`, por lo que el envío físico de MIDI sale por el UART a 115200 a través de Hairless, no a 31250 directo. El mismo Serial se usa para leer el feedback que llega desde `pedalera-return`.

## Compilar y subir

Con [Arduino CLI](https://arduino.github.io/arduino-cli/):

```powershell
arduino-cli core install arduino:avr
arduino-cli lib install "MIDI Library"
arduino-cli lib install "TM1637"
arduino-cli compile --fqbn arduino:avr:nano pedalera_auto-midi_controller
arduino-cli upload -p COM3 --fqbn arduino:avr:nano pedalera_auto-midi_controller
```

> Si `arduino-cli upload` da `Acceso denegado` en COM3, cerrar Hairless MIDI y el Monitor Serie/IDE antes de subir. Volver a abrir Hairless después de cargar el firmware.

Si la placa tiene bootloader antiguo, usar:

```powershell
arduino-cli upload -p COM3 --fqbn arduino:avr:nano:cpu=atmega328old pedalera_auto-midi_controller
```

También se puede abrir `pedalera_auto-midi_controller/pedalera_auto-midi_controller.ino` desde Arduino IDE o VS Code con la extensión de Arduino.

Librerías necesarias:

- `MIDI` (FortySevenEffects)
- `TM1637Display` (Avishorp)
- `EEPROM` (incluida en el core AVR)
- `Controller.h` / `Controller.cpp` (incluidos en la carpeta del sketch)

Última compilación verificada: **27 014 bytes de flash (87 %)** y **1 331 bytes de RAM global (64 %)**, quedando 717 bytes para variables locales/pila.

## Limitaciones y pendientes conocidos

- El menú MIDI todavía permite introducir valores hasta `255`; hay que validar que nota/CC queden en `0…127`.
- En una EEPROM virgen los slots 1…6 quedan vacíos (`0xFF`) hasta configurarlos; los slots 7/8 ya traen defaults.
- El bug de `syncfn()` (`lastsyncallflag == millis()`) sigue pendiente en modo pedalera.
- La grabación sin sincronizar (SW7) solo muestra `50` y no implementa la función.
- Las pulsaciones largas individuales y el cuarto par muestran códigos `12…17` y `84` sin función asignada (modo pedalera).
- El índice de pistas usa solo `ntrackuni` (`0…9`); las decenas mostradas en pantalla no seleccionan pista de forma coherente. Hay que definir si son 10 o 100 pistas.
- A7 se usa actualmente para SYNC; si se agregan pedales de expresión habrá que reasignar pines o separar un perfil MIDI-only.
- La reversa por pista y el half-speed (reproducción a media velocidad) no están implementados por ahora; `halve`/`double` sí están disponibles como cambio de longitud del loop.
- El feedback y los LEDs nuevos requieren la copia `super8_fb` y el segundo puerto loopMIDI; el Super8 original no los emite.
