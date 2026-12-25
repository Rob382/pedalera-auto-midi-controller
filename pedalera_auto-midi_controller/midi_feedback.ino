// Feedback de estado desde super8_fb (REAPER) hacia el Nano.
// super8_fb envia CC en canal MIDI 16 (status 0xBF), por el puerto loopMIDI
// "pedalera_fb" -> Hairless MIDI In -> Serial del Nano:
//   CC 100: 0 = ninguna pista seleccionada, 1..8 = pista seleccionada
//   CC 101: 0 = parada vacia, 1 = parada con contenido, 2 = reproduciendo,
//           3 = grabacion inicial (fijando longitud), 4 = overdub
// El parser ignora cualquier otro mensaje MIDI.

static const uint8_t FB_CANAL = 16;
static const uint8_t FB_CC_PISTA = 100;
static const uint8_t FB_CC_ESTADO = 101;
static const uint32_t FB_LED_BLINK_MS = 250;
static const uint32_t S8_DISPLAY_TOGGLE_MS = 500;

byte feedbackPista = 0;   // 0 = ninguna; 1..8 = loop seleccionado en Super8
byte feedbackEstado = 0;  // 0..4 segun el estado de la pista seleccionada

static byte fbParserEstado = 0; // 0 espera status, 1 espera CC, 2 espera valor
static byte fbParserCanal = 0;
static byte fbParserCC = 0;
static byte fbParserUltimoStatus = 0;

static bool fbLedPhase = true;
static unsigned long fbLedLast = 0;

static byte s8DisplayEstado = 0; // 0 = S8_x, 1 = LoPx
static unsigned long s8DisplayLast = 0;
static byte s8DisplayPistaDibujada = 255;

void resetFeedbackMidi() {
  feedbackPista = 0;
  feedbackEstado = 0;
  fbParserEstado = 0;
  fbParserCanal = 0;
  fbParserCC = 0;
  fbParserUltimoStatus = 0;
  fbLedPhase = true;
  fbLedLast = millis();
  s8DisplayEstado = 0;
  s8DisplayLast = millis();
  s8DisplayPistaDibujada = 255;
}

void aplicarFeedbackCC(byte cc, byte valor) {
  if (cc == FB_CC_PISTA && valor <= 8) {
    if (feedbackPista != valor) {
      feedbackPista = valor;
      fbLedPhase = true;
      fbLedLast = millis();
    }
  } else if (cc == FB_CC_ESTADO && valor <= 4) {
    if (feedbackEstado != valor) {
      feedbackEstado = valor;
      fbLedPhase = true;
      fbLedLast = millis();
    }
  }
}

void procesarFeedbackSerial() {
  while (Serial.available() > 0) {
    byte b = Serial.read();
    if (b & 0x80) {
      if ((b & 0xF0) == 0xB0) {
        fbParserCanal = (b & 0x0F) + 1;
        fbParserUltimoStatus = b;
        fbParserEstado = 1;
      } else {
        fbParserUltimoStatus = 0;
        fbParserEstado = 0;
      }
    } else {
      if (fbParserEstado == 1) {
        fbParserCC = b;
        fbParserEstado = 2;
      } else if (fbParserEstado == 2) {
        if (fbParserCanal == FB_CANAL) {
          aplicarFeedbackCC(fbParserCC, b);
        }
        // Soporte de running status para mensajes CC consecutivos.
        fbParserEstado = ((fbParserUltimoStatus & 0xF0) == 0xB0) ? 1 : 0;
      }
    }
  }
}

// LEDs en modo MIDI: D13 verde = play, D2 amarillo = rec.
//   sin seleccion o parada vacia -> ambos apagados
//   parada con contenido          -> verde parpadea solo
//   reproduciendo                 -> verde fijo
//   grabacion inicial             -> amarillo parpadea solo
//   overdub                       -> ambos parpadean
void actualizarLedsMidi() {
  unsigned long ahora = millis();
  if (ahora - fbLedLast >= FB_LED_BLINK_MS) {
    fbLedLast = ahora;
    fbLedPhase = !fbLedPhase;
  }

  bool verde = false;
  bool amarillo = false;
  if (feedbackPista > 0) {
    switch (feedbackEstado) {
      case 1: // parada con contenido
        verde = fbLedPhase;
        break;
      case 2: // reproduciendo
        verde = true;
        break;
      case 3: // grabacion inicial (pasada que fija la longitud)
        amarillo = fbLedPhase;
        break;
      case 4: // overdub
        verde = fbLedPhase;
        amarillo = fbLedPhase;
        break;
      default: // parada vacia
        break;
    }
  }
  digitalWrite(13, verde ? HIGH : LOW);
  digitalWrite(2, amarillo ? HIGH : LOW);
}

// Display para plantillas S8: alterna cada 500 ms entre S8_x y LoPx.
// x en S8_x: 1 = slot 8 (S8_1), 2 = slot 7 (S8_2).
// En LoPx se muestra el loop realmente seleccionado en Super8 (1..8), aunque
// no pertenezca a la plantilla activa; sin seleccion se muestra LoP-.
void mostrarPlantillaS8() {
  Display.setSegments(letter_S, 1, 0);
  Display.showNumberDec(8, false, 1, 1);
  Display.setSegments(blank, 1, 2); // segmento _ como separador
  Display.showNumberDec(midiplantilla == 7 ? 2 : 1, false, 1, 3);
  s8DisplayEstado = 0;
  s8DisplayLast = millis();
  s8DisplayPistaDibujada = 255;
}

void mostrarLoopS8() {
  Display.setSegments(letter_L, 1, 0);
  Display.setSegments(letter_O, 1, 1);
  Display.setSegments(letter_P, 1, 2);
  if (feedbackPista >= 1 && feedbackPista <= 8) {
    Display.showNumberDec(feedbackPista, false, 1, 3);
  } else {
    Display.setSegments(letter_Dash, 1, 3);
  }
  s8DisplayPistaDibujada = feedbackPista;
}

void actualizarDisplayS8() {
  if (!esPlantillaS8()) {
    return;
  }
  unsigned long ahora = millis();

  // Si se muestra LoPx y cambio la pista seleccionada, redibujar enseguida.
  if (s8DisplayEstado == 1 && s8DisplayPistaDibujada != feedbackPista) {
    mostrarLoopS8();
  }

  if (ahora - s8DisplayLast >= S8_DISPLAY_TOGGLE_MS) {
    s8DisplayLast = ahora;
    s8DisplayEstado = s8DisplayEstado ? 0 : 1;
    if (s8DisplayEstado == 0) {
      Display.setSegments(letter_S, 1, 0);
      Display.showNumberDec(8, false, 1, 1);
      Display.setSegments(blank, 1, 2);
      Display.showNumberDec(midiplantilla == 7 ? 2 : 1, false, 1, 3);
      s8DisplayPistaDibujada = 255;
    } else {
      mostrarLoopS8();
    }
  }
}
