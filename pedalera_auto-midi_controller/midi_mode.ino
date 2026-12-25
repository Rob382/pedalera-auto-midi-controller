// Entrada/salida del modo MIDI manteniendo ambos modos en el mismo firmware.
// Se entra desde pedalera con SW5+SW6 mantenidos 1.5 s.
// Se sale de MIDI con la misma combinacion: SW5+SW6 mantenidos 1.5 s y
// soltados despues. Mientras se mantiene la pareja no se envian mensajes MIDI
// de esos dos botones.

static const uint8_t MIDI_EXIT_SW5_PIN = 8;   // SW5
static const uint8_t MIDI_EXIT_SW6_PIN = 7;   // SW6
static const uint32_t MIDI_EXIT_HOLD_MS = 1500;

// LEDs que parpadean juntos cuando ya se cumplio el tiempo del combo:
// LED externo en D2 y LED integrado del Nano en D13.
static const uint8_t MODE_LED_A_PIN = 2;
static const uint8_t MODE_LED_B_PIN = 13;
static const uint32_t MODE_LED_BLINK_MS = 250;

static bool midiExitArmed = false;
static bool midiExitPairDown = false;
static bool midiExitPending = false;
static uint32_t midiExitPairStart = 0;

static bool cambioAMidiPendiente = false;
static bool modeBlinkActive = false;
static bool modeBlinkOn = false;
static uint32_t modeBlinkLast = 0;

void detenerParpadeoCambioModo() {
  modeBlinkActive = false;
  modeBlinkOn = false;
  digitalWrite(MODE_LED_A_PIN, LOW);
  digitalWrite(MODE_LED_B_PIN, LOW);
}

void iniciarParpadeoCambioModo() {
  modeBlinkActive = true;
  modeBlinkOn = true;
  modeBlinkLast = millis();
  digitalWrite(MODE_LED_A_PIN, HIGH);
  digitalWrite(MODE_LED_B_PIN, HIGH);
}

void actualizarParpadeoCambioModo() {
  if (!modeBlinkActive) {
    return;
  }
  uint32_t ahora = millis();
  if (ahora - modeBlinkLast >= MODE_LED_BLINK_MS) {
    modeBlinkLast = ahora;
    modeBlinkOn = !modeBlinkOn;
    digitalWrite(MODE_LED_A_PIN, modeBlinkOn ? HIGH : LOW);
    digitalWrite(MODE_LED_B_PIN, modeBlinkOn ? HIGH : LOW);
  }
}

// Se llama justo al activar midi_active desde la pedalera.
// La pareja SW5+SW6 todavia esta pulsada en ese momento, asi que se espera
// a que se suelte antes de permitir el combo de salida.
void prepararEntradaMidi() {
  midiExitArmed = false;
  midiExitPairDown = false;
  midiExitPending = false;
  midiExitPairStart = 0;
  detenerParpadeoCambioModo();
  resetFeedbackMidi();
}

// Pedalera -> MIDI: al cumplirse 1.5 s con SW5+SW6 se avisa con los dos LEDs
// parpadeando hasta que se suelten ambos botones; recien ahi se cambia de modo.
void iniciarCambioAMidi() {
  cambioAMidiPendiente = true;
  iniciarParpadeoCambioModo();
}

bool gestionarCambioAMidi() {
  if (!cambioAMidiPendiente) {
    return false;
  }
  bool sw5Down = (digitalRead(MIDI_EXIT_SW5_PIN) == HIGH);
  bool sw6Down = (digitalRead(MIDI_EXIT_SW6_PIN) == HIGH);
  if (sw5Down || sw6Down) {
    actualizarParpadeoCambioModo();
    return true; // mantener pulsado: seguir parpadeando
  }
  cambioAMidiPendiente = false;
  detenerParpadeoCambioModo();
  entrarModoMidi();
  return true;
}

void entrarModoMidi() {
  midi_active = true;
  prepararEntradaMidi();
  while (Serial.available() > 0) { Serial.read(); } // descartar bytes viejos
  alt = false;
  digitalWrite(2, LOW);
  digitalWrite(13, LOW);
  Display.clear();
  Display.setSegments(letter_M, 1, 0);
  Display.setSegments(letter_M, 1, 1);
  Display.setSegments(letter_I, 1, 2);
  Display.setSegments(letter_D, 1, 3);
  delay(750);
  midichanneldisplay();
}

// Devuelve true si el loop debe saltarse el procesamiento MIDI en esta vuelta
// (combo de salida en curso, o se acaba de volver a modo pedalera).
bool gestionarSalidaMidi() {
  bool sw5Down = (digitalRead(MIDI_EXIT_SW5_PIN) == HIGH);
  bool sw6Down = (digitalRead(MIDI_EXIT_SW6_PIN) == HIGH);
  bool bothDown = sw5Down && sw6Down;

  if (!midiExitArmed) {
    if (bothDown) {
      return true; // todavia sosteniendo los botones con los que se entro
    }
    midiExitArmed = true;
    return false;
  }

  if (bothDown) {
    if (!midiExitPairDown) {
      midiExitPairDown = true;
      midiExitPending = false;
      midiExitPairStart = millis();
    }
    if (!midiExitPending && (millis() - midiExitPairStart >= MIDI_EXIT_HOLD_MS)) {
      midiExitPending = true;
      iniciarParpadeoCambioModo();
    }
    if (midiExitPending) {
      actualizarParpadeoCambioModo();
    }
    return true; // no enviar MIDI mientras se mantiene la pareja
  }

  if (midiExitPairDown) {
    if (!midiExitPending) {
      // Se solto antes de 1.5 s: fue una pulsacion normal, no salir.
      midiExitPairDown = false;
      return false;
    }
    if (!sw5Down && !sw6Down) {
      // Se mantuvo el tiempo necesario y ya se soltaron ambos.
      midiExitPairDown = false;
      midiExitPending = false;
      detenerParpadeoCambioModo();
      salirModoMidi();
    } else {
      actualizarParpadeoCambioModo();
    }
    return true; // esperar a que se suelten ambos antes de volver a pedalera
  }

  return false;
}

void salirModoMidi() {
  resetS8LongPress();
  resetFeedbackMidi();
  midi_active = false;
  midi_menu_active = false;
  midi_menustate = 1;
  midichannelchanged = false;
  alt = false;
  digitalWrite(2, LOW);
  digitalWrite(13, LOW);

  // Limpiar todo el estado de pulsaciones de la pedalera para que no quede
  // ningun evento pendiente al volver al modo pedalera.
  bothchecker = false;
  longpressboth = false;
  longpress = false;
  longpress1 = false;
  shortpress = false;
  shortpress1 = false;
  longpress0 = false;
  longpress01 = false;
  shortpress0 = false;
  shortpress01 = false;
  longpressboth1 = false;
  longpressboth2 = false;
  longpressboth3 = false;
  longpressboth4 = false;
  longpress2 = false;
  longpress3 = false;
  longpress4 = false;
  longpress5 = false;
  longpress6 = false;
  longpress7 = false;
  shortpress2 = false;
  shortpress3 = false;
  shortpress4 = false;
  shortpress5 = false;
  shortpress6 = false;
  shortpress7 = false;
  button0pressed = false;
  button1pressed = false;
  button2pressed = false;
  button3pressed = false;
  button4pressed = false;
  button5pressed = false;
  button6pressed = false;
  button7pressed = false;
  buttonState = LOW;
  button1State = LOW;
  buttonStatePrevious = LOW;
  button1StatePrevious = LOW;
  buttonStateLongPress = false;
  button1StateLongPress = false;
  out_release_flag = true;
  out_release_flag1 = true;
  sum_botton_pessed = false;

  // Boton ALT
  button8StatePrevious = LOW;
  button8StateLongPress = false;
  shortpress8 = false;
  longpress8 = false;

  previousButtonMillis = millis();
  previousButton1Millis = millis();
  previousButton8Millis = millis();

  msgsent = false;
  Display.clear();
  inicio(); // muestra TRxx como al arrancar en modo pedalera
}
