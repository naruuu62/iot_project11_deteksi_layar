#pragma once
#include <Wire.h>
#include "config.h"

static bool luxOk = false;
static const uint8_t BH1750_ADDR = 0x23;

// ===== BH1750 (driver langsung lewat Wire) =====
// Memakai mode sekali ukur 0x20; mode kontinu 0x10 ditolak modul ini (kode I2C 4).
static uint8_t bhCmd(uint8_t c) {
  Wire.beginTransmission(BH1750_ADDR);
  Wire.write(c);
  return Wire.endTransmission();
}

static uint8_t bhStartMeasure() {
  uint8_t e = bhCmd(0x01);   // power on
  if (e) return e;
  return bhCmd(0x20);        // sekali ukur, resolusi tinggi
}

static bool bhInit() {
  Wire.end();
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(100000);
  delay(10);
  uint8_t e1 = bhCmd(0x01);
  uint8_t e2 = e1 ? e1 : bhCmd(0x20);
  if (e1)      Serial.printf("[SENSOR] BH1750 menolak power-on 0x01 (kode I2C %u)\n", e1);
  else if (e2) Serial.printf("[SENSOR] BH1750 menolak perintah ukur 0x20 (kode I2C %u)\n", e2);
  return e2 == 0;
}

inline void sensorBegin() {
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  digitalWrite(PIN_TRIG, LOW);
  delay(100);
  luxOk = bhInit();
  Serial.println(luxOk ? F("[SENSOR] BH1750 OK")
                       : F("[SENSOR] BH1750 tidak terdeteksi, lux dinonaktifkan"));
}

// ===== HC-SR04: jarak dalam cm, -1 bila tidak valid =====
inline float sonarReadCm() {
  digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  unsigned long us = pulseIn(PIN_ECHO, HIGH, ECHO_TIMEOUT_US);
  if (us == 0) return -1.0f;
  float cm = us * 0.0343f / 2.0f;
  if (cm < SONAR_MIN_CM || cm > SONAR_MAX_CM) return -1.0f;
  return cm;
}

// Membaca hasil ukur sebelumnya lalu memulai ukur berikutnya (tanpa menunggu).
// Bila gagal, inisialisasi ulang dicoba tiap 2 detik. Mengembalikan -1 bila belum ada hasil.
inline float luxRead() {
  static uint32_t lastTry = 0;
  if (!luxOk) {
    if (millis() - lastTry < 2000) return -1.0f;
    lastTry = millis();
    luxOk = bhInit();
    if (!luxOk) return -1.0f;
    Serial.println(F("[SENSOR] BH1750 OK (setelah coba ulang)"));
    return -1.0f;
  }
  if (Wire.requestFrom((int)BH1750_ADDR, 2) != 2) {
    Serial.println(F("[SENSOR] BH1750 gagal dibaca, mencoba inisialisasi ulang"));
    luxOk = false;
    lastTry = 0;
    return -1.0f;
  }
  uint16_t raw = ((uint16_t)Wire.read() << 8) | Wire.read();
  uint8_t e = bhStartMeasure();
  if (e) {
    Serial.printf("[SENSOR] BH1750 menolak perintah ukur (kode I2C %u), inisialisasi ulang\n", e);
    luxOk = false;
    lastTry = 0;
  }
  return raw / 1.2f;
}
