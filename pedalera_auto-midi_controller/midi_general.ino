void midifunction() {
  if (NUMBER_BUTTONS != 0) updateButtons();
  if (NUMBER_POTS != 0) updatePots();
  if (NUMBER_MUX_BUTTONS != 0) updateMuxButtons();
  if (NUMBER_MUX_POTS != 0) updateMuxPots();
}

// Las plantillas 1..6 envian por su mismo numero de canal.
// Las plantillas S8 (slot 7 = S8_2, slot 8 = S8_1) envian por canal MIDI 1.
byte canalDePlantilla(byte plantilla) {
  return (plantilla >= 7) ? 1 : plantilla;
}

bool esPlantillaS8() {
  return midiplantilla >= 7;
}

// Estado de pulsacion larga en plantillas S8 (botones 0..7 = SW1..SW8).
// La nota corta se envia al soltar antes del umbral; la larga se envia al
// alcanzar el umbral y su Note Off al soltar.
//   SW2, SW3, SW6, SW7 (sel de cada loop): corta = sel, larga = corta + 8 (undo de esa pista).
//   SW4: corta = 58 (toggle latch bar/loop), larga = 63 (halve).
//   SW5: corta = play/stop selected, larga = corta - 2 (clear selected).
//   SW8: corta = play all, larga = corta + 1 (kill).
static const unsigned long S8_LONG_PRESS_MS = 600;
static unsigned long s8PressStart[8] = {0, 0, 0, 0, 0, 0, 0, 0};
static bool s8PressActive[8] = {false, false, false, false, false, false, false, false};
static bool s8LongSent[8] = {false, false, false, false, false, false, false, false};
static byte s8LongNote[8] = {0, 0, 0, 0, 0, 0, 0, 0};
static byte s8LongChannel[8] = {0, 0, 0, 0, 0, 0, 0, 0};

// SW2..SW8 tienen accion corta/larga en las plantillas S8.
bool esBotonDualS8(int i) {
  return i >= 1 && i <= 7;
}

// Nota larga segun el boton; 255 si no aplica o se saldria del rango MIDI.
byte notaPulsacionLargaS8(int i, byte nota) {
  if (i == 3) return 63;                                      // SW4 halve
  if (i == 7) return (nota < 127) ? nota + 1 : 255;           // SW8 kill
  if (i == 4) return (nota >= 2) ? nota - 2 : 255;            // SW5 clear selected
  return (nota <= 119) ? nota + 8 : 255;                      // sel: undo de esa pista
}

void resetS8LongPress() {
  for (byte k = 0; k < 8; k++) {
    if (s8PressActive[k] && s8LongSent[k]) {
      MIDI.sendNoteOff(s8LongNote[k], 0, s8LongChannel[k]);
    }
    s8PressActive[k] = false;
    s8LongSent[k] = false;
  }
}

//*****************************************************************
void updateButtons() {

  byte plantillaIdx = midiplantilla - 1;
  bool plantillaS8 = esPlantillaS8();

  // Cycle through Button array
  for (int i = 0; i < NUMBER_BUTTONS; i = i + 1) {
    byte message = BUTTONS[i]->getValue();
    bool botonDualS8 = plantillaS8 && esBotonDualS8(i) && (command[plantillaIdx][i] == 0);

    if (botonDualS8) {
      byte nota = note[plantillaIdx][i];
      byte notaLarga = notaPulsacionLargaS8(i, nota);
      if (alt == false) {
        // Pulsacion: solo se registra el inicio para decidir corto/largo.
        if (message == 0) {
          s8PressStart[i] = millis();
          s8PressActive[i] = true;
          s8LongSent[i] = false;
        }
        // Mientras sigue pulsado: al cruzar el umbral se envia la nota larga.
        if (s8PressActive[i] && !s8LongSent[i]) {
          if ((millis() - s8PressStart[i] >= S8_LONG_PRESS_MS) && (notaLarga != 255)) {
            s8LongSent[i] = true;
            s8LongNote[i] = notaLarga;
            s8LongChannel[i] = midichannel;
            MIDI.sendNoteOn(notaLarga, 94, midichannel);
          }
        }
        // Al soltar: si fue largo se apaga la larga; si fue corto se envia la corta.
        if (message == 1 && s8PressActive[i]) {
          if (s8LongSent[i]) {
            MIDI.sendNoteOff(s8LongNote[i], 0, s8LongChannel[i]);
          } else {
            MIDI.sendNoteOn(nota, 94, midichannel);
            MIDI.sendNoteOff(nota, 0, midichannel);
          }
          s8PressActive[i] = false;
          s8LongSent[i] = false;
        }
      } else {
        // Con ALT no se envia MIDI: se cancela cualquier pulsacion pendiente.
        if (s8PressActive[i]) {
          if (s8LongSent[i]) {
            MIDI.sendNoteOff(s8LongNote[i], 0, s8LongChannel[i]);
          }
          s8PressActive[i] = false;
          s8LongSent[i] = false;
        }
      }
    } else {
      //  Button is pressed
      if (message == 0 && alt == false) {
        switch (command[plantillaIdx][i]) {
          case 0: //Note
            MIDI.sendNoteOn(note[plantillaIdx][i], 94, midichannel);
            break;
          case 1: //CC
            MIDI.sendControlChange(note[plantillaIdx][i], 127, midichannel);
            break;
          case 2: //Toggle
            if (BUTTONS[i]->Btoggle == 0) {
              MIDI.sendControlChange(note[plantillaIdx][i], 127, midichannel);
              BUTTONS[i]->Btoggle = 1;
            }
            else if (BUTTONS[i]->Btoggle == 1) {
              MIDI.sendControlChange(note[plantillaIdx][i], 0, midichannel);
              BUTTONS[i]->Btoggle = 0;
            }
            break;
        }
      }

      //  Button is not pressed
      if (message == 1) {
        switch (command[plantillaIdx][i]) {
          case 0:
            MIDI.sendNoteOff(note[plantillaIdx][i], 0, midichannel);
            break;
          case 1:
            MIDI.sendControlChange(note[plantillaIdx][i], 0, midichannel);
            break;
        }
      }
    }

    // ALT + SW1..SW8 selecciona la plantilla 1..8 (sin enviar MIDI).
    if (alt == true && message == 0 && i >= 0 && i < 8) {
      resetS8LongPress();
      midiplantilla = i + 1;
      midichannel = canalDePlantilla(midiplantilla);
      midichannelchanged = true;
      alt = false;
      digitalWrite(2, LOW);
    }
    BUTTONS[i]->Bchannel = midichannel;

    if (midichannelchanged == true) { midichanneldisplay(); }
  }
}
//*******************************************************************
void updateMuxButtons() {

  // Cycle through Mux Button array
  for (int i = 0; i < NUMBER_MUX_BUTTONS; i = i + 1) {

    MUXBUTTONS[i]->muxUpdate();
    byte message = MUXBUTTONS[i]->getValue();

    //  Button is pressed
    if (message == 0) {
      switch (MUXBUTTONS[i]->Bcommand) {
        case 0: //Note
          MIDI.sendNoteOn(MUXBUTTONS[i]->Bvalue, 127, MUXBUTTONS[i]->Bchannel);
          break;
        case 1: //CC
          MIDI.sendControlChange(MUXBUTTONS[i]->Bvalue, 127, MUXBUTTONS[i]->Bchannel);
          break;
        case 2: //Toggle
          if (MUXBUTTONS[i]->Btoggle == 0) {
            MIDI.sendControlChange(MUXBUTTONS[i]->Bvalue, 127, MUXBUTTONS[i]->Bchannel);
            MUXBUTTONS[i]->Btoggle = 1;
          }
          else if (MUXBUTTONS[i]->Btoggle == 1) {
            MIDI.sendControlChange(MUXBUTTONS[i]->Bvalue, 0, MUXBUTTONS[i]->Bchannel);
            MUXBUTTONS[i]->Btoggle = 0;
          }
          break;
      }
    }
    //  Button is not pressed
    if (message == 1) {
      switch (MUXBUTTONS[i]->Bcommand) {
        case 0:
          MIDI.sendNoteOff(MUXBUTTONS[i]->Bvalue, 0, MUXBUTTONS[i]->Bchannel);
          break;
        case 1:
          MIDI.sendControlChange(MUXBUTTONS[i]->Bvalue, 0, MUXBUTTONS[i]->Bchannel);
          break;
      }
    }
  }
}
//***********************************************************************
void midichanneldisplay(){
        midichannelchanged = false;
        if (esPlantillaS8()) {
          mostrarPlantillaS8();
          return;
        }
        Display.setSegments(letter_C, 1, 0);
        Display.setSegments(letter_X, 1, 1);
        Display.showNumberDec(midiplantilla, false, 2, 2);
}
//***********************************************************************
void updatePots() {
  for (int i = 0; i < NUMBER_POTS; i = i + 1) {
    byte potmessage = POTS[i]->getValue();
    if (potmessage != 255) MIDI.sendControlChange(POTS[i]->Pcontrol, potmessage, POTS[i]->Pchannel);
  }
}
//***********************************************************************
void updateMuxPots() {
  for (int i = 0; i < NUMBER_MUX_POTS; i = i + 1) {
    MUXPOTS[i]->muxUpdate();
    byte potmessage = MUXPOTS[i]->getValue();
    if (potmessage != 255) MIDI.sendControlChange(MUXPOTS[i]->Pcontrol, potmessage, MUXPOTS[i]->Pchannel);
  }
}
