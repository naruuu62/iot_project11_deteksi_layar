#pragma once
#include <Arduino.h>

// ===== Mode =====
#define DEMO_MODE        1   // 1 = T 20 dtk, snooze 30 dtk (demo); 0 = T 300 dtk, snooze 5 menit
#define TEST_RAW_MODE    0   // 1 = kirim setiap sampel mentah (pembanding uji efisiensi)
// Uji keamanan, normalnya 0. Jangan diaktifkan bersamaan.
#define TEST_WRONG_CA    0   // 1 = pakai CA palsu, TLS harus ditolak
#define TEST_WRONG_TOKEN 0   // 1 = pakai token salah, broker harus menolak (state=5)
#define FW_VERSION       "1.1.3"

// ===== Pin ESP32 =====
#define PIN_TRIG       5
#define PIN_ECHO       18
#define PIN_SDA        21
#define PIN_SCL        22
#define PIN_LED        25
#define PIN_BUZZER     26
#define PIN_BTN        27

// ===== Sensor =====
const uint32_t SONAR_INTERVAL_MS = 200;
const uint32_t LUX_INTERVAL_MS   = 3000;
const uint8_t MEDIAN_WINDOW      = 5;

const float SONAR_MIN_CM         = 2.0f;
const float SONAR_MAX_CM         = 400.0f;
const uint32_t ECHO_TIMEOUT_US   = 30000;

// ===== Zona =====
const float PRESENT_MAX_CM        = 150.0f;
const float DEFAULT_NEAR_ENTER_CM = 25.0f;
const float DEFAULT_NEAR_EXIT_CM  = 35.0f;

const float CAL_ENTER_RATIO = 0.70f;
const float CAL_EXIT_RATIO  = 0.85f;
const float CAL_MIN_CM      = 30.0f;

// ===== Skor (leaky bucket) =====
const float SCORE_UP        = 1.0f;
const float SCORE_DOWN      = 0.5f;
const float DARK_LUX_ENTER  = 20.0f;   // histeresis gelap: masuk < 20, keluar > 30 lux
const float DARK_LUX_EXIT   = 30.0f;
const float DARK_FACTOR     = 1.5f;
const float WARN_RATIO      = 0.5f;
const float SCORE_CAP_RATIO = 1.5f;

#if DEMO_MODE
const float ALARM_T = 20.0f;
const uint32_t SNOOZE_MS = 30000;
#else
const float ALARM_T = 300.0f;
const uint32_t SNOOZE_MS = 300000;
#endif

// ===== Buzzer =====
const unsigned int BUZZER_FREQ = 2500;

// ===== Tombol =====
const uint32_t DEBOUNCE_MS   = 40;
const uint32_t LONG_PRESS_MS = 3000;

// ===== Ringkasan =====
const uint32_t SUMMARY_MS = 5000;
const uint8_t ALARM_HISTORY = 16;

// ===== ThingsBoard Cloud =====
#define TB_HOST "mqtt.thingsboard.cloud"
#define MQTT_PORT 8883
#define MQTT_CLIENT_ID "esp32-jarak-layar-001"
#define TELEMETRY_TOPIC  "v1/devices/me/telemetry"
#define ATTRIBUTES_TOPIC "v1/devices/me/attributes"

// ===== Buffer dan pengiriman MQTT =====
const uint8_t QUEUE_LEN_HI = 40;   // event + atribut
const uint8_t QUEUE_LEN_LO = 60;   // ringkasan, 60 x 5 dtk = sekitar 5 menit
#define WIFI_TX_POWER  WIFI_POWER_11dBm
const uint32_t PUB_MIN_INTERVAL_MS = 200;   // maks 5 pesan/dtk agar tidak diputus server
#define MSG_MAX 256

// ===== NTP =====
#define NTP_SERVER_1 "pool.ntp.org"
#define NTP_SERVER_2 "time.google.com"
