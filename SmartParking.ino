/*
  Smart Parking System - Arduino Uno
  Fitur: GPIO, External Interrupt (ISR), Timer/PWM (servo), I2C (LCD),
         EEPROM, UART (Serial), Watchdog Timer, Debouncing, Non-blocking millis(), FSM
  Board  : Arduino Uno
  Library: LiquidCrystal I2C (Frank de Brabander) -> install lewat Library Manager
           Servo, EEPROM, Wire, avr/wdt sudah bawaan Arduino IDE
  Sensor IR FC-51 output LOW saat ada objek di depannya.
*/
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>
#include <EEPROM.h>
#include <avr/wdt.h>

// ---------- Konfigurasi pin ----------
const uint8_t PIN_EMERGENCY = 2;   // INT0
const uint8_t PIN_IR_IN     = 4;
const uint8_t PIN_IR_OUT    = 5;
const uint8_t PIN_CAP_UP    = 6;
const uint8_t PIN_CAP_DOWN  = 7;
const uint8_t PIN_BUZZER    = 8;
const uint8_t PIN_SERVO     = 9;   // PWM (Timer1)
const uint8_t PIN_LED_GREEN = 10;
const uint8_t PIN_LED_RED   = 11;

// ---------- Konstanta ----------
const uint8_t  EEPROM_MAGIC   = 0xA5;
const uint8_t  ADDR_MAGIC     = 0;
const uint8_t  ADDR_CAPACITY  = 1;
const uint8_t  ADDR_COUNT     = 2;
const uint8_t  CAP_MIN = 1, CAP_MAX = 20;
const uint16_t GATE_OPEN_MS   = 3000;
const uint16_t DEBOUNCE_MS    = 50;
const uint8_t  SERVO_CLOSED   = 0;
const uint8_t  SERVO_OPEN     = 90;

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo gate;

// ---------- State machine ----------
enum State { IDLE, GATE_OPEN, EMERGENCY };
State state = IDLE;

uint8_t capacity = 5;
uint8_t carCount = 0;
unsigned long gateOpenedAt = 0;
unsigned long buzzerUntil  = 0;

volatile bool emergencyFlag = false;          // diubah oleh ISR
volatile unsigned long lastIsrMs = 0;

// ---------- Tombol dengan debouncing ----------
struct Button {
  uint8_t pin;
  bool stable;
  bool lastRead;
  unsigned long lastChange;
};
Button btnIn   = {PIN_IR_IN,    HIGH, HIGH, 0};
Button btnOut  = {PIN_IR_OUT,   HIGH, HIGH, 0};
Button btnUp   = {PIN_CAP_UP,   HIGH, HIGH, 0};
Button btnDown = {PIN_CAP_DOWN, HIGH, HIGH, 0};

// true sekali saat tombol/sensor baru aktif (falling edge)
bool pressed(Button &b) {
  bool r = digitalRead(b.pin);
  if (r != b.lastRead) { b.lastChange = millis(); b.lastRead = r; }
  if (millis() - b.lastChange > DEBOUNCE_MS && r != b.stable) {
    b.stable = r;
    return (r == LOW);
  }
  return false;
}

// ---------- ISR ----------
void onEmergency() {
  unsigned long now = millis();
  if (now - lastIsrMs > 200) {     // debouncing sederhana di ISR
    emergencyFlag = !emergencyFlag;
    lastIsrMs = now;
  }
}

// ---------- EEPROM ----------
void loadSettings() {
  if (EEPROM.read(ADDR_MAGIC) != EEPROM_MAGIC) {      // pertama kali dinyalakan
    EEPROM.update(ADDR_MAGIC, EEPROM_MAGIC);
    EEPROM.update(ADDR_CAPACITY, capacity);
    EEPROM.update(ADDR_COUNT, 0);
  }
  capacity = EEPROM.read(ADDR_CAPACITY);
  carCount = EEPROM.read(ADDR_COUNT);
  // validasi data yang tidak masuk akal
  if (capacity < CAP_MIN || capacity > CAP_MAX) capacity = 5;
  if (carCount > capacity) carCount = 0;
}
void saveSettings() {
  EEPROM.update(ADDR_CAPACITY, capacity);   // update() hanya menulis jika nilai berubah
  EEPROM.update(ADDR_COUNT, carCount);
}

// ---------- Output ----------
void beep(uint16_t ms) { digitalWrite(PIN_BUZZER, HIGH); buzzerUntil = millis() + ms; }

void showStatus() {
  uint8_t freeSlot = capacity - carCount;
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Terisi: "); lcd.print(carCount); lcd.print("/"); lcd.print(capacity);
  lcd.setCursor(0, 1);
  lcd.print(freeSlot > 0 ? "Silakan masuk" : "PARKIR PENUH");
  digitalWrite(PIN_LED_GREEN, freeSlot > 0);
  digitalWrite(PIN_LED_RED,   freeSlot == 0);
}

void openGate()  { gate.write(SERVO_OPEN);   gateOpenedAt = millis(); state = GATE_OPEN; }
void closeGate() { gate.write(SERVO_CLOSED); state = IDLE; }

void setup() {
  wdt_disable();
  Serial.begin(9600);

  pinMode(PIN_EMERGENCY, INPUT_PULLUP);
  pinMode(PIN_IR_IN,     INPUT_PULLUP);
  pinMode(PIN_IR_OUT,    INPUT_PULLUP);
  pinMode(PIN_CAP_UP,    INPUT_PULLUP);
  pinMode(PIN_CAP_DOWN,  INPUT_PULLUP);
  pinMode(PIN_BUZZER,    OUTPUT);
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_RED,   OUTPUT);

  attachInterrupt(digitalPinToInterrupt(PIN_EMERGENCY), onEmergency, FALLING);

  gate.attach(PIN_SERVO);
  gate.write(SERVO_CLOSED);           // kondisi aman saat start

  lcd.init();
  lcd.backlight();
  lcd.print("Smart Parking");
  lcd.setCursor(0, 1);
  lcd.print("Booting...");

  loadSettings();
  Serial.print(F("[BOOT] EEPROM -> kapasitas="));
  Serial.print(capacity);
  Serial.print(F(" isi="));
  Serial.println(carCount);

  delay(1000);                        // hanya sekali saat boot
  showStatus();
  wdt_enable(WDTO_2S);                // reset otomatis jika program hang > 2 detik
}

void loop() {
  wdt_reset();
  unsigned long now = millis();

  // matikan buzzer tanpa delay()
  if (buzzerUntil && now > buzzerUntil && state != EMERGENCY) {
    digitalWrite(PIN_BUZZER, LOW);
    buzzerUntil = 0;
  }

  // ----- cek flag dari ISR -----
  if (emergencyFlag && state != EMERGENCY) {
    state = EMERGENCY;
    gate.write(SERVO_OPEN);
    digitalWrite(PIN_BUZZER, HIGH);
    digitalWrite(PIN_LED_RED, HIGH);
    digitalWrite(PIN_LED_GREEN, LOW);
    lcd.clear(); lcd.print("!! DARURAT !!");
    lcd.setCursor(0, 1); lcd.print("Palang terbuka");
    Serial.println(F("[ISR] Darurat aktif"));
  } else if (!emergencyFlag && state == EMERGENCY) {
    digitalWrite(PIN_BUZZER, LOW);
    closeGate();
    showStatus();
    Serial.println(F("[ISR] Darurat selesai"));
  }

  switch (state) {
    case IDLE:
      if (pressed(btnIn)) {
        if (carCount < capacity) {
          carCount++; saveSettings(); openGate(); showStatus();
          Serial.print(F("[IN] Mobil masuk, isi=")); Serial.println(carCount);
        } else {
          beep(400);
          Serial.println(F("[IN] Ditolak: parkir penuh"));
        }
      }
      if (pressed(btnOut)) {
        if (carCount > 0) {
          carCount--; saveSettings(); openGate(); showStatus();
          Serial.print(F("[OUT] Mobil keluar, isi=")); Serial.println(carCount);
        } else {
          Serial.println(F("[OUT] Diabaikan: isi sudah 0 (input tidak valid)"));
        }
      }
      if (pressed(btnUp) && capacity < CAP_MAX) {
        capacity++; saveSettings(); beep(80); showStatus();
        Serial.print(F("[CFG] Kapasitas=")); Serial.println(capacity);
      }
      if (pressed(btnDown) && capacity > CAP_MIN && capacity > carCount) {
        capacity--; saveSettings(); beep(80); showStatus();
        Serial.print(F("[CFG] Kapasitas=")); Serial.println(capacity);
      }
      break;

    case GATE_OPEN:
      pressed(btnIn); pressed(btnOut);           // tetap baca agar edge tidak dobel
      if (now - gateOpenedAt >= GATE_OPEN_MS) {  // non-blocking timer
        closeGate();
        Serial.println(F("[GATE] Palang ditutup"));
      }
      break;

    case EMERGENCY:
      break;                                     // semua input diabaikan
  }
}
