#include <Servo.h>

const int hastighetPin  = A0;
const int styrePin      = A1;
const int escVenstrePin = 6;
const int escHoyrePin   = 5;

const int STYRE_SENTER   = 1440;  // målt hvileverdi
const int STYRE_DODSONE  = 30;    // µs rundt senter som ignoreres

Servo escVenstre;
Servo escHoyre;

void setup() {
  Serial.begin(9600);
  Serial.println("Initializing..");
  escVenstre.attach(escVenstrePin);
  escHoyre.attach(escHoyrePin);

  escVenstre.writeMicroseconds(1500);
  escHoyre.writeMicroseconds(1500);
  delay(4000);   // ESC kalibrerer og piper
  Serial.println("Ready");
  Serial.println();
  delay(1000);
}

void loop() {
  long gass  = pulseIn(hastighetPin, HIGH, 25000);
  long styre = pulseIn(styrePin, HIGH, 25000);

  if (gass == 0 || styre == 0) {
    escVenstre.writeMicroseconds(1500);
    escHoyre.writeMicroseconds(1500);
    delay(20);
    return;
  }

  gass  = constrain(gass, 1500, 1660);
  if (gass <= 1550) gass = 1500;
  styre = constrain(styre, 900, 2000);

  float fart = (gass - 1500) / 160.0;          // 0.0 - 1.0

  long avvik = styre - STYRE_SENTER;           // kan være negativ
  if (abs(avvik) < STYRE_DODSONE) avvik = 0;
  float sving = constrain(avvik / 550.0, -1.0, 1.0);

  float venstre = fart;
  float hoyre   = fart;
  if (sving > 0) hoyre   = fart * (1.0 - sving);
  if (sving < 0) venstre = fart * (1.0 + sving);

  int usVenstre = constrain(1500 + (int)(venstre * 500), 1500, 2000);
  int usHoyre   = constrain(1500 + (int)(hoyre   * 500), 1500, 2000);

  escVenstre.writeMicroseconds(usVenstre);
  escHoyre.writeMicroseconds(usHoyre);

  Serial.print("gass: ");   Serial.print(gass);
  Serial.print("  styre: "); Serial.print(styre);
  Serial.print("  V: ");    Serial.print(usVenstre);
  Serial.print("  H: ");    Serial.println(usHoyre);

  delay(10);
}