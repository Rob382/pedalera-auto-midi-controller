// Mapa de EEPROM v2 y migracion desde el mapa v1.
// Las direcciones y constantes estan definidas en pedalera_auto-midi_controller.ino.

// Si la EEPROM no tiene el marcador del mapa v2, copia la configuracion
// MIDI desde las direcciones antiguas (621..748) a las nuevas (800..927).
// Los bancos de pedalera se quedan en 0..799 y no necesitan copiarse.
// La escritura del marcador se hace al final: si se corta la alimentacion
// a mitad de la migracion, al siguiente arranque se vuelve a intentar.
void eepromInit() {
  bool magiaOk = (EEPROM.read(EEPROM_LAYOUT_MAGIC1_ADDR) == EEPROM_LAYOUT_MAGIC1) &&
                 (EEPROM.read(EEPROM_LAYOUT_MAGIC2_ADDR) == EEPROM_LAYOUT_MAGIC2);

  if (magiaOk) {
    // Mapa ya inicializado. Si en el futuro cambia la version, aqui se
    // agregara la migracion correspondiente.
    uint8_t version = EEPROM.read(EEPROM_LAYOUT_VERSION_ADDR);
    if (version == EEPROM_LAYOUT_VERSION) {
      return;
    }
    // Version desconocida: por ahora no sobrescribir datos.
    return;
  }

  // Migracion v1 -> v2: copiar la configuracion MIDI a zona segura.
  for (uint8_t i = 0; i < 64; i++) {
    EEPROM.update(EEPROM_NOTES_START + i, EEPROM.read(EEPROM_OLD_NOTES_START + i));
    EEPROM.update(EEPROM_COMMANDS_START + i, EEPROM.read(EEPROM_OLD_COMMANDS_START + i));
  }

  EEPROM.update(EEPROM_LAYOUT_MAGIC1_ADDR, EEPROM_LAYOUT_MAGIC1);
  EEPROM.update(EEPROM_LAYOUT_MAGIC2_ADDR, EEPROM_LAYOUT_MAGIC2);
  EEPROM.update(EEPROM_LAYOUT_VERSION_ADDR, EEPROM_LAYOUT_VERSION);
}

void loadMidiConfig() {
  for (uint8_t canal = 0; canal < 8; canal++) {
    for (uint8_t boton = 0; boton < 8; boton++) {
      uint16_t offset = (canal * 8) + boton;
      note[canal][boton] = EEPROM.read(EEPROM_NOTES_START + offset);
      command[canal][boton] = EEPROM.read(EEPROM_COMMANDS_START + offset);
    }
  }
}
