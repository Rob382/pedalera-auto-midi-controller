// Mapa de EEPROM v4 y migraciones desde v1/v2/v3.
// Las direcciones y constantes estan definidas en pedalera_auto-midi_controller.ino.

// Notas por defecto de las plantillas S8 (canal MIDI 1), indexadas por SW1..SW8.
// Fila 0 = slot 7 = S8_2 (loops 5..8). Fila 1 = slot 8 = S8_1 (loops 1..4).
// Pulsacion corta / larga (600 ms):
//   SW2, SW3, SW6, SW7: sel del loop / undo de esa pista (nota corta + 8:
//     66..69 -> 74..77 en S8_1; 70..73 -> 78..81 en S8_2).
//   SW4: 58 = toggle latch bar/loop / 63 = halve.
//   SW5: 61 = play/stop selected / 59 = clear selected (nota corta - 2).
//   SW8: 64 = play all / 65 = kill (nota corta + 1).
// El resto: 60 = rec/overdub selected,
//   S8_2: 70..73 = sel loops 5..8; S8_1: 66..69 = sel loops 1..4.
const uint8_t S8_DEFAULT_NOTES[2][8] PROGMEM = {
  {60, 70, 71, 58, 61, 72, 73, 64}, // slot 7: S8_2 (loops 5..8)
  {60, 66, 67, 58, 61, 68, 69, 64}  // slot 8: S8_1 (loops 1..4)
};

// Escribe con EEPROM.update() las notas y comandos por defecto de S8_1/S8_2.
// Solo se escribe el byte si su valor actual es distinto. No toca los slots 1..6
// ni los bancos de pedalera (0..799).
void aplicarDefaultsS8() {
  for (uint8_t fila = 0; fila < 2; fila++) {
    uint8_t slot = 6 + fila; // 6 = slot 7 (S8_2), 7 = slot 8 (S8_1)
    for (uint8_t boton = 0; boton < 8; boton++) {
      uint16_t offset = (slot * 8) + boton;
      uint8_t nota = pgm_read_byte(&S8_DEFAULT_NOTES[fila][boton]);
      EEPROM.update(EEPROM_NOTES_START + offset, nota);
      EEPROM.update(EEPROM_COMMANDS_START + offset, 0);
    }
  }
}

// Migracion v3 -> v4: SW4 de S8_1/S8_2 pasa de double (62, NOTE) a
// toggle latch bar/loop (58). Solo cambia el byte si conserva el default
// anterior (NOTE 62); no pisa una nota personalizada.
void migrarS8V4() {
  for (uint8_t fila = 0; fila < 2; fila++) {
    uint8_t slot = 6 + fila;
    uint16_t offset = (slot * 8) + 3; // SW4
    uint16_t addrNota = EEPROM_NOTES_START + offset;
    uint16_t addrCmd = EEPROM_COMMANDS_START + offset;
    if (EEPROM.read(addrNota) == 62 && EEPROM.read(addrCmd) == 0) {
      EEPROM.update(addrNota, 58);
    }
  }
}

// Si la EEPROM no tiene el marcador del mapa, copia la configuracion MIDI
// desde las direcciones antiguas (621..748) a las nuevas (800..927), aplica los
// valores por defecto de S8 y escribe la marca/version. Los bancos de pedalera
// se quedan en 0..799 y no se tocan.
// La escritura del marcador se hace al final: si se corta la alimentacion a
// mitad de la migracion, al siguiente arranque se vuelve a intentar.
void eepromInit() {
  bool magiaOk = (EEPROM.read(EEPROM_LAYOUT_MAGIC1_ADDR) == EEPROM_LAYOUT_MAGIC1) &&
                 (EEPROM.read(EEPROM_LAYOUT_MAGIC2_ADDR) == EEPROM_LAYOUT_MAGIC2);

  if (magiaOk) {
    uint8_t version = EEPROM.read(EEPROM_LAYOUT_VERSION_ADDR);
    if (version == EEPROM_LAYOUT_VERSION) {
      return;
    }
    if (version == 2) {
      // v2 -> v4: los slots 7/8 pasan a ser S8_2/S8_1 con notas por defecto
      // (incluido SW4 = 58). Los slots 1..6 conservan lo configurado.
      aplicarDefaultsS8();
      EEPROM.update(EEPROM_LAYOUT_VERSION_ADDR, EEPROM_LAYOUT_VERSION);
    } else if (version == 3) {
      // v3 -> v4: SW4 de S8 pasa de double a toggle latch bar/loop.
      migrarS8V4();
      EEPROM.update(EEPROM_LAYOUT_VERSION_ADDR, EEPROM_LAYOUT_VERSION);
    }
    // Version desconocida: por ahora no sobrescribir datos.
    return;
  }

  // Migracion v1 -> v4: copiar la configuracion MIDI a zona segura y aplicar
  // los valores por defecto de las plantillas S8.
  for (uint8_t i = 0; i < 64; i++) {
    EEPROM.update(EEPROM_NOTES_START + i, EEPROM.read(EEPROM_OLD_NOTES_START + i));
    EEPROM.update(EEPROM_COMMANDS_START + i, EEPROM.read(EEPROM_OLD_COMMANDS_START + i));
  }

  aplicarDefaultsS8();

  EEPROM.update(EEPROM_LAYOUT_MAGIC1_ADDR, EEPROM_LAYOUT_MAGIC1);
  EEPROM.update(EEPROM_LAYOUT_MAGIC2_ADDR, EEPROM_LAYOUT_MAGIC2);
  EEPROM.update(EEPROM_LAYOUT_VERSION_ADDR, EEPROM_LAYOUT_VERSION);
}

void loadMidiConfig() {
  for (uint8_t plantilla = 0; plantilla < 8; plantilla++) {
    for (uint8_t boton = 0; boton < 8; boton++) {
      uint16_t offset = (plantilla * 8) + boton;
      note[plantilla][boton] = EEPROM.read(EEPROM_NOTES_START + offset);
      command[plantilla][boton] = EEPROM.read(EEPROM_COMMANDS_START + offset);
    }
  }
}
