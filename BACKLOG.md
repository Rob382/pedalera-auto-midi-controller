# Backlog

Pendientes anotados para no olvidarlos (no urgentes salvo que se indique).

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

## Control MIDI para reverse
- Agregar control MIDI (y boton de UI) para `reverse` de todas las pistas y de la pista seleccionada.
- De momento no es urgente; cuando se haga, actualizar mapeo del Nano/plantillas y documentacion.
