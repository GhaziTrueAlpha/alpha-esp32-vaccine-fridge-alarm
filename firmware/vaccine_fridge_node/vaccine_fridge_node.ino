#include <WiFi.h>
#include <PubSubClient.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <time.h>
#include <string.h>
#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif
#include "alarm_core.h"

#define TEMP_PIN 4
#define DOOR_PIN 27
#define BUZZER_PIN 26
#define LED_PIN 25
#define SAMPLE_INTERVAL_MS 5000UL

WiFiClient net;
PubSubClient mqtt(net);
OneWire oneWire(TEMP_PIN);
DallasTemperature sensors(&oneWire);
AlarmConfig config;
AlarmState state;
unsigned long lastSampleMs = 0, nextWifiAttempt = 0, nextMqttAttempt = 0, mqttBackoffMs = 1000;
float lastTempC = NAN;
const char* TELEMETRY_TOPIC = "clinic/" DEVICE_ID "/telemetry";
const char* ALARM_TOPIC = "clinic/" DEVICE_ID "/alarm";
const char* STATUS_TOPIC = "clinic/" DEVICE_ID "/status";

String telemetryJson(long epoch, float tempC, bool doorOpen, AlarmKind kind) {
  float shown = isnan(tempC) ? -999.0f : tempC;
  char out[256];
  snprintf(out, sizeof(out), "{\"fw\":\"%s\",\"epoch\":%ld,\"temp_c\":%.2f,\"door_open\":%s,\"alarm\":\"%s\",\"min_c\":%.2f,\"max_c\":%.2f,\"excursion\":%s,\"tamper\":%s,\"buffered\":%d}",
           FIRMWARE_VERSION, epoch, shown, doorOpen ? "true" : "false", alarm_name(kind), state.min_seen_c, state.max_seen_c,
           state.excursion_active ? "true" : "false", state.tamper_latched ? "true" : "false", 0);
  return String(out);
}

String alarmJson(AlarmKind kind, float tempC) {
  float shown = isnan(tempC) ? -999.0f : tempC;
  char out[222];
  snprintf(out, sizeof(out), "{\"active\":%s,\"kind\":\"%s\",\"temp_c\":%.2f,\"min_c\":%.2f,\"max_c\":%.2f,\"tamper\":%s,\"door_open\":%s}",
           kind != ALARM_OK ? "true" : "false", alarm_name(kind), shown, state.min_seen_c, state.max_seen_c,
           state.tamper_latched ? "true" : "false", state.door_open ? "true" : "false");
  return String(out);
}

void maintainNetwork() {
  if (WiFi.status() != WL_CONNECTED) {
    if (millis() >= nextWifiAttempt) { WiFi.reconnect(); nextWifiAttempt = millis() + 5000UL; }
    return;
  }
  if (mqtt.connected() || millis() < nextMqttAttempt) return;
  String clientId = "fridge-" + String((uint32_t)(ESP.getEfuseMac() & 0xFFFFFF), HEX);
  bool ok;
  if (strlen(MQTT_USER) > 0) ok = mqtt.connect(clientId.c_str(), MQTT_USER, MQTT_PASS, STATUS_TOPIC, 1, true, "{\"online\":false}");
  else ok = mqtt.connect(clientId.c_str(), nullptr, nullptr, STATUS_TOPIC, 1, true, "{\"online\":false}");
  if (ok) {
    mqttBackoffMs = 1000;
    mqtt.publish(STATUS_TOPIC, "{\"online\":true}", true);
    mqtt.publish(ALARM_TOPIC, alarmJson(state.kind, lastTempC).c_str(), true);
  } else {
    nextMqttAttempt = millis() + mqttBackoffMs;
    mqttBackoffMs = min(mqttBackoffMs * 2UL, 60000UL);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(DOOR_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  config.min_c = MIN_TEMP_C;
  config.max_c = MAX_TEMP_C;
  config.door_grace_ms = DOOR_GRACE_MS;
  sensors.begin();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(512);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  configTime(0, 0, "pool.ntp.org");
}

void loop() {
  maintainNetwork();
  mqtt.loop();
  unsigned long now = millis();
  if (now - lastSampleMs < SAMPLE_INTERVAL_MS) return;
  lastSampleMs = now;
  bool doorOpen = digitalRead(DOOR_PIN) == HIGH;
  sensors.requestTemperatures();
  float tempC = sensors.getTempCByIndex(0);
  lastTempC = tempC;
  AlarmKind kind = alarm_update(state, config, tempC, doorOpen, now);
  time_t raw = time(nullptr);
  long epoch = raw >= 1700000000 ? (long)raw : 0L;
  if (mqtt.connected()) {
    String payload = telemetryJson(epoch, tempC, doorOpen, kind);
    mqtt.publish(TELEMETRY_TOPIC, payload.c_str());
    mqtt.publish(ALARM_TOPIC, alarmJson(kind, tempC).c_str(), true);
  }
  bool active = kind != ALARM_OK;
  digitalWrite(LED_PIN, active ? HIGH : LOW);
  digitalWrite(BUZZER_PIN, active ? HIGH : LOW);
}
