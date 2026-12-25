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

// Estado de pulsacion para SW4 (double/halve) y SW8 (play all/kill) en S8.
// La nota corta se envia al soltar antes del umbral; la larga (nota+1) se envia
// al alcanzar el umbral y su Note Off al soltar.
static const unsigned long S8_LONG_PRESS_MS = 600;
static unsigned long s8PressStart[2] = {0, 0};
static bool s8PressActive[2] = {false, false};
static bool s8LongSent[2] = {false, false};
static byte s8LongNote[2] = {0, 0};
static byte s8LongChannel[2] = {0, 0};

byte indiceBotonDualS8(int i) {
  if (i == 3) return 0; // SW4
  if (i == 7) return 1; // SW8
  return 255;
}

void resetS8LongPress() {
  for (byte k = 0; k < 2; k++) {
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
    byte dualIdx = indiceBotonDualS8(i);
    bool botonDualS8 = plantillaS8 && (dualIdx != 255) && (command[plantillaIdx][i] == 0);

    if (botonDualS8) {
      byte nota = note[plantillaIdx][i];
      if (alt == false) {
        // Pulsacion: solo se registra el inicio para decidir corto/largo.
        if (message == 0) {
          s8PressStart[dualIdx] = millis();
          s8PressActive[dualIdx] = true;
          s8LongSent[dualIdx] = false;
        }
        // Mientras sigue pulsado: al cruzar el umbral se envia la nota larga.
        if (s8PressActive[dualIdx] && !s8LongSent[dualIdx]) {
          if ((millis() - s8PressStart[dualIdx] >= S8_LONG_PRESS_MS) && (nota < 127)) {
            s8LongSent[dualIdx] = true;
            s8LongNote[dualIdx] = nota + 1;
            s8LongChannel[dualIdx] = midichannel;
            MIDI.sendNoteOn(nota + 1, 94, midichannel);
          }
        }
        // Al soltar: si fue largo se apaga la larga; si fue corto se envia la corta.
        if (message == 1 && s8PressActive[dualIdx]) {
          if (s8LongSent[dualIdx]) {
            MIDI.sendNoteOff(s8LongNote[dualIdx], 0, s8LongChannel[dualIdx]);
          } else {
            MIDI.sendNoteOn(nota, 94, midichannel);
            MIDI.sendNoteOff(nota, 0, midichannel);
          }
          s8PressActive[dualIdx] = false;
          s8LongSent[dualIdx] = false;
        }
      } else {
        // Con ALT no se envia MIDI: se cancela cualquier pulsacion pendiente.
        if (s8PressActive[dualIdx]) {
          if (s8LongSent[dualIdx]) {
            MIDI.sendNoteOff(s8LongNote[dualIdx], 0, s8LongChannel[dualIdx]);
          }
          s8PressActive[dualIdx] = false;
          s8LongSent[dualIdx] = false;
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
