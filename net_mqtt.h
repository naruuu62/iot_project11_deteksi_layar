#pragma once
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <sys/time.h>
#include <time.h>
#include "config.h"
#include "secrets.h"
#include "test_ca_salah.h"

#if TEST_WRONG_TOKEN
  #define MQTT_TOKEN_USED "tokenSalahUntukUjiKeamanan"
#else
  #define MQTT_TOKEN_USED TB_TOKEN
#endif

// Jaringan berjalan di task terpisah (core 0) agar tidak menghambat logika edge (core 1).

// kind 0 = telemetri (isi JSON tanpa kurung kurawal), 1 = atribut (JSON utuh).
// createdMs dipakai untuk menghitung cap waktu saat dikirim.
struct NetMsg { uint8_t kind; uint32_t createdMs; char payload[MSG_MAX]; };

static QueueHandle_t   netQHi, netQLo;   // Hi: event + atribut, Lo: ringkasan
static WiFiClientSecure tlsClient;
static PubSubClient     mqtt(tlsClient);
static volatile bool     netConnected = false;
static volatile uint32_t netPublished = 0;
static volatile uint32_t netDropped   = 0;

inline bool netIsConnected()      { return netConnected; }
inline uint32_t netPublishedCount() { return netPublished; }
inline uint32_t netDroppedCount()   { return netDropped; }
inline uint32_t netPending() {
  return (netQHi ? uxQueueMessagesWaiting(netQHi) : 0) + (netQLo ? uxQueueMessagesWaiting(netQLo) : 0);
}

// Epoch dalam ms, 0 bila NTP belum sinkron
inline uint64_t netNowMs() {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  if (tv.tv_sec < 1700000000) return 0;
  return (uint64_t)tv.tv_sec * 1000ULL + tv.tv_usec / 1000;
}

// ===== Antrean: bila penuh, data terlama dibuang =====
inline void netEnqueue(QueueHandle_t q, uint8_t kind, const char* payload) {
  NetMsg m; m.kind = kind; m.createdMs = millis();
  strlcpy(m.payload, payload, sizeof(m.payload));
  if (xQueueSend(q, &m, 0) != pdTRUE) {
    NetMsg old; xQueueReceive(q, &old, 0);
    netDropped++;
    xQueueSend(q, &m, 0);
  }
}

inline void netSendTelemetry(const char* values, bool highPriority = false) {
  netEnqueue(highPriority ? netQHi : netQLo, 0, values);
}

inline void netSendAttributes(const char* json) { netEnqueue(netQHi, 1, json); }

// ts = epoch sekarang - umur pesan, sehingga data luring tetap berwaktu kejadian
static bool netPublishMsg(const NetMsg& m) {
  if (m.kind == 1) return mqtt.publish(ATTRIBUTES_TOPIC, m.payload);
  static char out[MSG_MAX + 48];
  uint64_t ts = netNowMs() - (uint64_t)(uint32_t)(millis() - m.createdMs);
  snprintf(out, sizeof out, "{\"ts\":%llu,\"values\":{%s}}", (unsigned long long)ts, m.payload);
  return mqtt.publish(TELEMETRY_TOPIC, out);
}

// ===== Task jaringan: WiFi -> NTP -> MQTT TLS -> kirim antrean =====
static void netTask(void*) {
  uint32_t lastWifi = 0, lastMqtt = 0;
  bool ntpStarted = false;

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  WiFi.setTxPower(WIFI_TX_POWER);
  lastWifi = millis();

  for (;;) {
    uint32_t now = millis();

    if (WiFi.status() != WL_CONNECTED) {
      netConnected = false;
      if (now - lastWifi > 20000) {
        Serial.println(F("[NET] WiFi putus, mencoba lagi..."));
        WiFi.disconnect();
        WiFi.begin(WIFI_SSID, WIFI_PASS);
        WiFi.setTxPower(WIFI_TX_POWER);
        lastWifi = now;
      }
      vTaskDelay(pdMS_TO_TICKS(250));
      continue;
    }

    if (!ntpStarted) {
      configTime(0, 0, NTP_SERVER_1, NTP_SERVER_2);
      ntpStarted = true;
      Serial.println(F("[NET] WiFi OK, sinkron NTP..."));
    }
    if (netNowMs() == 0) { vTaskDelay(pdMS_TO_TICKS(250)); continue; }   // TLS butuh jam benar

    if (!mqtt.connected()) {
      netConnected = false;
      if (lastMqtt == 0 || now - lastMqtt > 5000) {
        lastMqtt = now;
        Serial.println(F("[NET] Menyambung MQTT TLS 8883..."));
        if (mqtt.connect(MQTT_CLIENT_ID, MQTT_TOKEN_USED, NULL)) {
          Serial.println(F("[NET] MQTT tersambung"));
          netConnected = true;
        } else {
          char e[100] = "";
          tlsClient.lastError(e, sizeof e);
          Serial.printf("[NET] MQTT gagal state=%d tls='%s'\n", mqtt.state(), e);
        }
      }
      vTaskDelay(pdMS_TO_TICKS(100));
      continue;
    }

    netConnected = true;
    // Satu pesan per PUB_MIN_INTERVAL_MS, antrean prioritas tinggi lebih dulu
    static uint32_t lastPub = 0;
    if (now - lastPub >= PUB_MIN_INTERVAL_MS) {
      NetMsg m;
      QueueHandle_t qs[2] = { netQHi, netQLo };
      for (uint8_t k = 0; k < 2; k++) {
        if (xQueueReceive(qs[k], &m, 0) == pdTRUE) {
          if (netPublishMsg(m)) { netPublished++; lastPub = now; }
          else xQueueSendToFront(qs[k], &m, 0);
          break;
        }
      }
    }
    mqtt.loop();
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

inline void netBegin() {
  netQHi = xQueueCreate(QUEUE_LEN_HI, sizeof(NetMsg));
  netQLo = xQueueCreate(QUEUE_LEN_LO, sizeof(NetMsg));
#if TEST_WRONG_CA
  tlsClient.setCACert(WRONG_CA);
  Serial.println(F("[UJI] TEST_WRONG_CA aktif: memakai CA palsu"));
#else
  tlsClient.setCACert(ROOT_CA);   // verifikasi CA, jangan diganti setInsecure()
#endif
#if TEST_WRONG_TOKEN
  Serial.println(F("[UJI] TEST_WRONG_TOKEN aktif: memakai token salah"));
#endif
  mqtt.setServer(TB_HOST, MQTT_PORT);
  mqtt.setBufferSize(512);
  mqtt.setKeepAlive(30);
  mqtt.setSocketTimeout(10);
  xTaskCreatePinnedToCore(netTask, "net", 12288, NULL, 1, NULL, 0);
}
