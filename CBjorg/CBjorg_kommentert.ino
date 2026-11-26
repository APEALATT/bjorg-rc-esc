// ============================================================
// Bjørg: styring av to børstede ESC-er (Hobbywing QuicRun 1060)
// fra en RC-mottaker via Arduino.
//
// Mottakeren sender RC-pulser (1000–2000 µs) på A0 (gass) og
// A1 (styring). Arduino leser pulsbredden og sender nye pulser
// til hver sin ESC. Styring skjer med fartsforskjell mellom
// venstre og høyre motor (differensialtrekk).
// ============================================================

#include <Servo.h>   // lager RC-pulser (50 Hz) som ESC-ene forstår

// ---------- Pinner ----------
const int hastighetPin  = A0;   // gasskanal fra mottaker
const int styrePin      = A1;   // styrekanal fra mottaker
const int escVenstrePin = 6;    // signal til venstre ESC
const int escHoyrePin   = 5;    // signal til høyre ESC

// ---------- Innstillinger ----------
const int STYRE_SENTER   = 1440;  // målt hvileverdi for styringen (µs)
const int STYRE_DODSONE  = 30;    // µs rundt senter som ignoreres (hindrer svinging av støy)

// Ett Servo-objekt per ESC (ESC-en leser signalet som en servo)
Servo escVenstre;
Servo escHoyre;

void setup() {
  Serial.begin(9600);                 // seriell monitor for feilsøking
  Serial.println("Initializing..");

  // Koble Servo-objektene til pinnene
  escVenstre.attach(escVenstrePin);
  escHoyre.attach(escHoyrePin);

  // Send nøytral (1500 µs) med en gang. ESC-en kalibrerer gassområdet
  // ved oppstart og forventer nøytral. Ellers går den ikke klar.
  escVenstre.writeMicroseconds(1500);
  escHoyre.writeMicroseconds(1500);

  delay(4000);   // ESC kalibrerer og piper (3 pip = 3S, deretter ett langt)
  Serial.println("Ready");
  Serial.println();
  delay(1000);
}

void loop() {
  // ---------- 1. Les signalene fra mottakeren ----------
  // pulseIn måler hvor lenge pinnen er HIGH (µs).
  // Timeout 25 ms: gir 0 hvis det ikke kommer noen puls.
  // Typene er "long" (med fortegn) for å unngå feil ved utregning av negative tall.
  long gass  = pulseIn(hastighetPin, HIGH, 25000);
  long styre = pulseIn(styrePin, HIGH, 25000);

  // ---------- 2. Sikkerhet: signal tapt ----------
  // Ingen puls (0) betyr tapt kontakt med senderen/mottakeren.
  // Da stoppes begge motorer (1500 µs = nøytral), og loop starter på nytt.
  if (gass == 0 || styre == 0) {
    escVenstre.writeMicroseconds(1500);
    escHoyre.writeMicroseconds(1500);
    delay(20);
    return;
  }

  // ---------- 3. Begrens og rens inngangsverdiene ----------
  gass  = constrain(gass, 1500, 1660);   // bare fremover: 1500 (stopp) til 1660 (full gass)
  if (gass <= 1550) gass = 1500;         // dødsone på gassen: ignorerer små utslag/støy nær nøytral
  styre = constrain(styre, 900, 2000);   // styrekanalens gyldige område

  // ---------- 4. Regn om til fart (0.0 – 1.0) ----------
  float fart = (gass - 1500) / 160.0;    // 0.0 = stopp, 1.0 = full fart

  // ---------- 5. Regn om til sving (-1.0 – 1.0) ----------
  long avvik = styre - STYRE_SENTER;           // avstand fra senter, kan være negativ
  if (abs(avvik) < STYRE_DODSONE) avvik = 0;   // innenfor dødsonen regnes det som rett frem
  float sving = constrain(avvik / 550.0, -1.0, 1.0);  // negativ = venstre, positiv = høyre

  // ---------- 6. Fordel farten mellom motorene ----------
  // Utgangspunkt: begge motorer får full fart.
  // Svinger du til høyre bremses høyre motor, og omvendt.
  float venstre = fart;
  float hoyre   = fart;
  if (sving > 0) hoyre   = fart * (1.0 - sving);   // sving høyre: høyre motor saktere
  if (sving < 0) venstre = fart * (1.0 + sving);   // sving venstre: venstre motor saktere (sving er negativ)

  // ---------- 7. Regn om til ESC-puls ----------
  // 1500 µs = stopp, 2000 µs = full fart fremover.
  // constrain sikrer at verdien aldri havner utenfor dette området.
  int usVenstre = constrain(1500 + (int)(venstre * 500), 1500, 2000);
  int usHoyre   = constrain(1500 + (int)(hoyre   * 500), 1500, 2000);

  // ---------- 8. Send pulsene til ESC-ene ----------
  escVenstre.writeMicroseconds(usVenstre);
  escHoyre.writeMicroseconds(usHoyre);

  // ---------- 9. Skriv verdiene til Serial Monitor (feilsøking) ----------
  // V = puls til venstre ESC, H = puls til høyre ESC
  Serial.print("gass: ");   Serial.print(gass);
  Serial.print("  styre: "); Serial.print(styre);
  Serial.print("  V: ");    Serial.print(usVenstre);
  Serial.print("  H: ");    Serial.println(usHoyre);

  delay(10);   // kort pause mellom hver runde
}
