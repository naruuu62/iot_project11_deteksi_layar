#pragma once
#include "config.h"

static uint32_t blipUntil = 0;
static bool buzState = false;

// Buzzer pasif: butuh sinyal nada (tone)
inline void buzzerSet(bool on) {
  if (on == buzState) return;
  buzState = on;
  if (on) {
    tone(PIN_BUZZER, BUZZER_FREQ);
  } else {
    noTone(PIN_BUZZER);
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW);
  }
}

inline void actuatorBegin() {
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_LED, LOW);
  digitalWrite(PIN_BUZZER, LOW);
}

inline void actuatorBlip(uint32_t ms, uint32_t nowMs) { blipUntil = nowMs + ms; }

inline void actuatorUpdate(bool warn, bool alarm, uint32_t nowMs) {
  digitalWrite(PIN_LED, (warn || alarm) ? HIGH : LOW);
  bool buz = false;
  if (alarm) buz = (nowMs % 1000) < 300;   // bip 300 ms tiap 1 detik
  if ((int32_t)(blipUntil - nowMs) > 0) buz = true;
  buzzerSet(buz);
}
