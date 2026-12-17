#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <ESP32Servo.h>

// กำหนดขาอุปกรณ์
#define DHTPIN 12
#define DHTTYPE DHT22
#define RELAY_PIN 25
#define SERVO_PIN 14
#define LED_GREEN 26
#define LED_RED 27

// สร้าง Object
LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHTPIN, DHTTYPE);
Servo fanServo;

// ตัวแปรจับเวลาแบบไม่บล็อก (millis)
unsigned long prevDhtMillis = 0;
const unsigned long dhtInterval = 5000; // อ่านค่าทุก 5 วินาที

unsigned long prevServoMillis = 0;
const unsigned long servoInterval = 15; // ความเร็วการหมุนพัดลม

// ตัวแปรสถานะ
bool isFanRunning = false;
int servoPos = 0;
int servoStep = 1;

void initLCD() {
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Starting...!");
  delay(1500);
  lcd.clear();
}

void displayLCD(float temp, float hum) {
  lcd.clear();
  // บรรทัดที่ 1: อุณหภูมิ
  lcd.setCursor(0, 0);
  lcd.print("Temp: " + String(temp, 1) + " C");
  // บรรทัดที่ 2: ความชื้น
  lcd.setCursor(0, 1);
  lcd.print("Hum:  " + String(hum, 1) + " %");
}

void setup() {
  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);

  // ค่าเริ่มต้น (สภาวะปกติ)
  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(LED_GREEN, HIGH);
  digitalWrite(LED_RED, LOW);

  initLCD();
  dht.begin();
  fanServo.attach(SERVO_PIN, 500, 2400);
  fanServo.write(0);
}

void loop() {
  unsigned long currentMillis = millis();

  // 1. อ่านค่า DHT และอัปเดตจอ LCD + เช็กเงื่อนไขทุกๆ 5 วินาที
  if (currentMillis - prevDhtMillis >= dhtInterval || prevDhtMillis == 0) {
    prevDhtMillis = currentMillis;

    float humidity = dht.readHumidity();
    float temperature = dht.readTemperature();

    if (isnan(humidity) || isnan(temperature)) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("DHT Read Error!");
      return;
    }

    // แสดงผลบน LCD (บรรทัด 1 อุณหภูมิ, บรรทัด 2 ความชื้น)
    displayLCD(temperature, humidity);

    // ตรวจสอบเงื่อนไขอุณหภูมิ
    if (temperature >= 33.0) {
      // สภาวะร้อนกว่าปกติ (>= 33°C)
      digitalWrite(RELAY_PIN, HIGH); // Relay ทำงาน
      digitalWrite(LED_RED, HIGH);   // ไฟแดงติด
      digitalWrite(LED_GREEN, LOW);  // ไฟเขียวดับ
      isFanRunning = true;
    } else {
      // สภาวะปกติ (< 33°C)
      digitalWrite(RELAY_PIN, LOW);  // Relay ไม่ทำงาน
      digitalWrite(LED_GREEN, HIGH); // ไฟเขียวติด
      digitalWrite(LED_RED, LOW);    // ไฟแดงดับ
      isFanRunning = false;
    }
  }

  // 2. ควบคุมการหมุนของ Servo (พัดลม) โดยไม่บล็อกการทำงานอื่น
  if (isFanRunning && (currentMillis - prevServoMillis >= servoInterval)) {
    prevServoMillis = currentMillis;
    servoPos += servoStep;

    if (servoPos >= 180 || servoPos <= 0) {
      servoStep = -servoStep; // สลับทิศทางหมุนไป-กลับ
    }
    fanServo.write(servoPos);
  }
}