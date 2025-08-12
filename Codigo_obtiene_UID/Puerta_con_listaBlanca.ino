#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define RST_PIN   9
#define SS_PIN   10
#define LED_VERDE 6
#define LED_ROJO  7
#define BUZZER    5

MFRC522 mfrc522(SS_PIN, RST_PIN);
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Lista blanca de UIDs
byte uidPermitidos[][7] = {
  {0xCD, 0x47, 0x06, 0x21},                 // UID #1 (4 bytes)
  {0x1B, 0xED, 0x39, 0x02},                 // UID #2 (4 bytes)
  {0x04, 0xD1, 0xCE, 0x3D, 0x24, 0x02, 0x89} // UID #3 (7 bytes)
};
byte tamanosUID[] = {4, 4, 7};
const byte totalUIDs = sizeof(tamanosUID) / sizeof(tamanosUID[0]);

// -------------------- FUNCIONES --------------------
bool uidEnLista(byte leido[], byte size) {
  for (byte i = 0; i < totalUIDs; i++) {
    if (size != tamanosUID[i]) continue;
    bool igual = true;
    for (byte j = 0; j < size; j++) {
      if (leido[j] != uidPermitidos[i][j]) {
        igual = false;
        break;
      }
    }
    if (igual) return true;
  }
  return false;
}

void imprimirUIDenSerialYLCD(const MFRC522::Uid &uid) {
  Serial.print("UID detectado:");
  lcd.setCursor(0, 1);
  lcd.print("UID: ");
  for (byte k = 0; k < 10; k++) lcd.print(' ');
  lcd.setCursor(5, 1);

  for (byte i = 0; i < uid.size; i++) {
    Serial.print(uid.uidByte[i], HEX);
    if (i < uid.size - 1) Serial.print(" ");
    if (uid.uidByte[i] < 0x10) lcd.print('0');
    lcd.print(uid.uidByte[i], HEX);
  }
  Serial.println();
}

void beep(uint16_t onMs, uint16_t offMs, byte times) {
  for (byte i = 0; i < times; i++) {
    digitalWrite(BUZZER, HIGH);
    delay(onMs);
    digitalWrite(BUZZER, LOW);
    if (i < times - 1) delay(offMs);
  }
}

void feedbackPermitido() {
  Serial.println("ACCESO PERMITIDO");
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("ACCESO PERMITIDO");
  digitalWrite(LED_VERDE, HIGH);
  beep(200, 0, 1); // 1 pitido corto
  delay(600);
  digitalWrite(LED_VERDE, LOW);
}

void feedbackDenegado() {
  Serial.println("ACCESO DENEGADO");
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("ACCESO DENEGADO");
  lcd.setCursor(0, 1); lcd.print("Sin permiso");
  digitalWrite(LED_ROJO, HIGH);
  beep(180, 120, 3); // 3 pitidos cortos
  delay(200);
  beep(500, 0, 1);   // 1 pitido largo final
  digitalWrite(LED_ROJO, LOW);
}

// -------------------- SETUP --------------------
void setup() {
  Serial.begin(9600);
  SPI.begin();
  mfrc522.PCD_Init();

  pinMode(LED_VERDE, OUTPUT);
  pinMode(LED_ROJO, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Esperando tag...");
  lcd.setCursor(0, 1); lcd.print("PenguinPass");

  Serial.println("Esperando tarjeta...");
}

// -------------------- LOOP --------------------
void loop() {
  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial())   return;

  imprimirUIDenSerialYLCD(mfrc522.uid);

  if (uidEnLista(mfrc522.uid.uidByte, mfrc522.uid.size)) {
    feedbackPermitido();
  } else {
    feedbackDenegado();
  }

  mfrc522.PICC_HaltA();
  delay(300);
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Esperando tag...");
}

