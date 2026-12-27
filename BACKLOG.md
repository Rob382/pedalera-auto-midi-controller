# Backlog

Pendientes anotados para no olvidarlos (no urgentes salvo que se indique).

## [PIN] Revisar ancla de latch bar en la primera vuelta
- Estado actual: el ciclo de `bars: xN` se ancla al inicio de la region/time selection recien cuando REAPER detecta la vuelta (el salto al inicio del loop). Si se arranca la reproduccion en medio de la region, la primera pasada cuenta desde el punto de arranque y no desde el inicio real de la seleccion; desde la primera vuelta ya queda anclado al inicio de la region/time selection.
- Es utilizable asi (validado en uso), pero no conforma del todo: revisar tras un tiempo de uso. Si en la practica no afecta, descartar este pendiente.
- Si se decide resolverlo: un ReaScript auxiliar (Lua) lee `reaper.GetCursorPosition()` (cursor de edicion, el triangulo verde) o el inicio de la time selection/region y lo pasa al JSFX por `gmem[]` (o ext state), con el comportamiento actual como respaldo si el script no esta activo. Tambien permitiria anclar al cursor verde aunque se mueva durante la reproduccion.

## Play all / stop all separados (mismo boton, corto/largo)
- Tener `stop all` y `play all` como acciones separadas en el JSFX.
- Asignarlas al mismo boton de la pedalera:
  - pulsacion corta: `stop all` (si ya esta todo parado, no hace nada).
  - pulsacion larga: `play all`.
- Respetar latch (latch all / latch sel), latch bar/loop y el resto del comportamiento de transporte.
- Implica cambios en el firmware del Nano (pulsacion larga configurable para ese boton) y en las plantillas S8 / mapeo del JSFX.

## Programar pulsaciones largas desde el menu de la pedalera
- Poder configurar desde el menu MIDI del Nano la nota/accion de pulsacion larga de cada boton y plantilla.
- Hoy la pedalera solo programa la nota corta; en S8 la nota larga se deriva con offsets fijos en el firmware.
- En las plantillas S8, SW4 corta ya envia el toggle `latch bar`/`latch loop` (nota 58) y su larga envia 63 (`clear selected` en el JSFX); SW5 larga envia 59 (`play-reset selected`). `double` (62) y `halve` (55) quedan disponibles por MIDI/UI sin boton fisico.

## Multiplo de compases de latch bar por MIDI
- El boton `bars: xN` de la UI ya permite cualquier entero de 1 a 16 compases por ciclo de latch bar (se ajusta arrastrando hacia arriba/abajo, como `length`); falta exponerlo por MIDI/CC o pulsacion larga para cambiarlo desde la pedalera.
- El ciclo de latch bar se ancla al inicio de la region/time selection al detectar la vuelta de la reproduccion (no hay API de JSFX para leer la seleccion de tiempo directamente). Si se quiere conocer el inicio exacto de la seleccion antes de la primera vuelta (o anclar a un marker por nombre), haria falta un script de REAPER auxiliar (ReaScript + gmem) que pase la posicion al JSFX.

## Control MIDI para reverse
- Agregar control MIDI (y boton de UI) para `reverse` de todas las pistas y de la pista seleccionada.
- De momento no es urgente; cuando se haga, actualizar mapeo del Nano/plantillas y documentacion.
