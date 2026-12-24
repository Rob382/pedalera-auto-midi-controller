# Pedalera-auto-midi-controller (BETA)

Proyecto de hardware y firmware para modificar un pedal looper de guitarra agregando una botonera programable (Arduino Nano) que automatiza secuencias de pulsaciones y que también funciona como controlador MIDI por USB.

El firmware conserva los dos modos en el mismo sketch:

- **Modo MIDI:** es el modo inicial al encender; convierte los 8 botones en 8 comandos MIDI configurables por plantilla, para usar la pedalera como controlador desde una laptop mediante Hairless MIDI.
- **Modo pedalera:** controla las salidas de los CD4066 que simulan las pulsaciones del looper, con sincronización a metrónomo y 40 bancos de configuraciones guardadas en EEPROM.

## Modos de uso

### Modo MIDI

- **Es el modo inicial al encender.** El display TM1637 muestra `CH 1`…`CH 8` según el canal/plantilla activa (`C`, `H`, tercer dígito en blanco y el número de canal). El tercer dígito se deja vacío porque solo hay 8 canales y se usa como espaciador.
- **Pasar a modo pedalera:** mantener **SW5 + SW6** durante 1.5 s. Al cumplirse ese tiempo, los LEDs de **D2** y **D13** parpadean juntos de forma indefinida hasta que se sueltan ambos botones; recién entonces se cambia de modo y se muestra el track actual (`TR0x`, por ejemplo `TR00`).
- Mientras se mantiene la pareja SW5 + SW6 para cambiar de modo, no se envían mensajes MIDI de esos dos botones.
- **Menú MIDI:** mantener pulsado **ALT** durante 1.5 s.
- **Cambiar de plantilla / canal:** pulsar **ALT** y luego **SW1…SW8** para seleccionar la plantilla 1…8 (`CH 1`…`CH 8`).
- Cada plantilla tiene 8 botones configurables como:
  - `NOTE` (Note On al pulsar, Note Off al soltar; velocidad 94)
  - `CC` (CC 127 al pulsar, CC 0 al soltar)
  - `Toggle CC` (alterna CC 127 / CC 0 en cada pulsación)

Actualmente hay **8 plantillas × 8 botones = 64 comandos MIDI**. La plantilla seleccionada coincide con el canal MIDI (`1…8`).

### Configurar un botón MIDI (nota/CC y función)

Cada botón de cada canal/plantilla guarda dos valores en EEPROM:

- **Valor (`note`):** número de nota o de CC (`0…127` para MIDI).
- **Función (`command`):** `0` = `NOTE`, `1` = `CC`, `2` = `Toggle CC` (`TOGG`).

En una EEPROM nueva o migrada desde una EEPROM virgen estos valores pueden estar en `255` (`0xFF`). En ese caso el botón **no envía nada** porque `command = 255` no coincide con `NOTE`, `CC` ni `TOGG`. Cambiar de canal con `ALT + SW` no envía MIDI: solo selecciona el canal/plantilla.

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
8. Salir del menú con **SW7** (`PLAY` y luego el canal `CH n`).

Notas:

- Usar valores `0…127` para nota/CC. El menú actual permite hasta `255`; validar ese rango queda como pendiente.
- Para `CC` y `Toggle CC`, el número editado es el número de controlador CC.
- Los cambios se guardan con `EEPROM.update()`: solo se escribe la EEPROM cuando el valor cambia.

### Diagnóstico: no llega MIDI a Hairless / loopMIDI / Reaper

- En Hairless activa **Debug MIDI messages**; al pulsar un botón configurado deben aparecer `Note On/Off` o `Control Change`.
- Si Hairless no muestra nada y loopMIDI sigue con **Total data = 0**:
  - Verifica que el display esté en `CH 1`…`CH 8` y que `ALT` esté apagado (si `ALT` está activo, los botones cambian de canal en vez de enviar MIDI).
  - Revisa que el botón tenga una función `FUNC` válida configurada en la EEPROM (ver sección anterior).
  - Cierra el Monitor Serie de Arduino y cualquier programa que esté usando el COM del Nano.
  - Confirma que Hairless use el puerto COM correcto a **115200** baudios.
- En Reaper, el puerto de loopMIDI debe estar habilitado como **MIDI Input** y la pista debe tener seleccionada esa entrada MIDI con **Monitor input** activo.

### Modo pedalera

- Normalmente el display TM1637 muestra en qué track está: `TR0x` (por ejemplo `TR00`, `TR01`, …), además de mensajes de función cuando corresponde.
- **Volver a modo MIDI:** mantener pulsados **SW5 + SW6** durante 1.5 s. Los LEDs de **D2** y **D13** parpadean juntos hasta que se sueltan ambos botones; recién entonces se muestra `MIDI` y luego `CH 1`…`CH 8`.
- **Menú de configuración de pedalera:** mantener pulsados **SW1 + SW2** durante 1.5 s.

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
| LED ALT | **D2** | Salida digital |
| LED ALL / syncall | **D12** | Salida digital |
| LED SYNC / clic | **D13** | LED integrado del Nano |
| CD4066 Play/Rec (`sw1ctrl`) | **D9** | Salida digital |
| CD4066 Stop (`sw2ctrl`) | **D10** | Salida digital |
| CD4066 Undo (`sw3ctrl`) | **D14 / A0** | Salida digital |
| CD4066 Prev/Abajo (`sw4ctrl`) | **D16 / A2** | Salida digital |
| CD4066 Next/Arriba (`sw5ctrl`) | **D15 / A1** | Salida digital |

Los botones se leen como `INPUT` y activos en **HIGH**, igual que en el firmware original.

## EEPROM (mapa v2)

La EEPROM del ATmega328P tiene 1024 bytes. El mapa actual separa los bancos de pedalera de la configuración MIDI para evitar que se sobrescriban entre sí:

| Direcciones | Uso |
|---|---|
| `0…799` | 40 bancos de pedalera × 20 bytes (10 decenas + 10 unidades por banco) |
| `800…863` | `note[8][8]` — valores de nota/CC de MIDI |
| `864…927` | `command[8][8]` — tipo de comando MIDI (`0` NOTE, `1` CC, `2` Toggle CC) |
| `928…999` | Libre |
| `1000…1002` | Marca de mapa (`'P'`, `'M'`) y versión (`2`) |
| `1003…1023` | Libre |

### Migración automática desde el mapa anterior

Al arrancar, `eepromInit()` comprueba si existe la marca del mapa v2. Si no existe, copia una sola vez la configuración MIDI desde las direcciones antiguas (`621…684` notas y `685…748` comandos) a las nuevas (`800…863` y `864…927`) y después escribe la marca y la versión.

- Los bancos de pedalera no se mueven: siguen en `0…799`.
- Antes de actualizar el firmware conviene respaldar la EEPROM del Nano.
- Los datos que ya se hubieran corrompido en los bancos `31…37` por el solapamiento anterior no se pueden reconstruir; la migración solo garantiza que la configuración MIDI quede en una zona segura.
- Las direcciones antiguas no se borran; dejan de usarse al quedar activo el mapa v2.

### Cuidado de la EEPROM (ciclos de escritura)

La EEPROM del ATmega328P tiene una vida limitada de escrituras, así que el firmware evita escribir innecesariamente:

- **Arranque normal:** `eepromInit()` solo hace `EEPROM.read()` de la marca y la versión; si el mapa v2 ya está inicializado, no escribe nada. `loadMidiConfig()` solo lee `note[][]` y `command[][]`.
- **Migración v1 → v2:** es la única escritura automática de arranque y ocurre una sola vez. Usa `EEPROM.update()` (no `EEPROM.write()`), que solo escribe el byte cuando el valor nuevo es distinto del actual. La marca y la versión se escriben al final, así que si se corta la alimentación a mitad de la migración, el siguiente arranque la reintenta.
- **Guardado desde los menús:** los cambios de bancos de pedalera y de configuración MIDI usan `EEPROM.update()`; nunca `EEPROM.write()`.
- **Grabar firmware nuevo por USB no borra la EEPROM:** al volver a arrancar, la marca v2 sigue ahí y no se repite la migración ni se escriben valores por defecto. Aun así, conviene respaldar la EEPROM antes de reprogramar.
- Regla para futuros cambios: leer primero y usar `EEPROM.update()` (modo upgrade) en lugar de `EEPROM.write()`; si un dato ya está en EEPROM, no reescribirlo en cada arranque.

## MIDI por USB con laptop

El Nano no tiene USB-MIDI nativo; usa su conversor USB-serial. Por ahora el firmware trabaja con **Hairless MIDI<->Serial Bridge** a **115200 baudios**:

1. Conectar el Nano por USB e instalar el driver del chip USB-serial (CH340/CH341 o FTDI según la placa).
2. Abrir Hairless MIDI y seleccionar el puerto COM del Nano a **115200 baudios**.
3. Activar el puerto MIDI virtual de Hairless y seleccionarlo como entrada en la DAW.
4. En la pedalera, entrar a modo MIDI y probar los botones.

> Nota: el sketch llama a `MIDI.begin()` y después a `Serial.begin(115200)`, por lo que el envío físico de MIDI sale por el UART a 115200 a través de Hairless, no a 31250 directo.

## Compilar y subir

Con [Arduino CLI](https://arduino.github.io/arduino-cli/):

```powershell
arduino-cli core install arduino:avr
arduino-cli lib install "MIDI Library"
arduino-cli lib install "TM1637"
arduino-cli compile --fqbn arduino:avr:nano pedalera_auto-midi_controller
arduino-cli upload -p COM3 --fqbn arduino:avr:nano pedalera_auto-midi_controller
```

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

## Limitaciones y pendientes conocidos

- El menú MIDI todavía permite introducir valores hasta `255`; hay que validar que nota/CC queden en `0…127` y definir valores por defecto para una EEPROM nueva.
- La plantilla seleccionada y el canal MIDI están acoplados (`1…8`); falta decidir si se separan.
- El bug de `syncfn()` (`lastsyncallflag == millis()`) sigue pendiente en modo pedalera.
- La grabación sin sincronizar (SW7) solo muestra `50` y no implementa la función.
- Las pulsaciones largas individuales y el cuarto par muestran códigos `12…17` y `84` sin función asignada.
- El índice de pistas usa solo `ntrackuni` (`0…9`); las decenas mostradas en pantalla no seleccionan pista de forma coherente. Hay que definir si son 10 o 100 pistas.
- A7 se usa actualmente para SYNC; si se agregan pedales de expresión habrá que reasignar pines o separar un perfil MIDI-only.
