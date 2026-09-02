#include <WiFi.h>
#include <PubSubClient.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Preferences.h>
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
#define PERSIST_INTERVAL_MS 300000UL
#define DOOR_DEBOUNCE_MS 50UL
#define BUFFER_SIZE 24

struct BufferedSample { long epoch; float temp_c; bool door_open; uint8_t alarm; };
WiFiClient net;
PubSubClient mqtt(net);
OneWire oneWire(TEMP_PIN);
DallasTemperature sensors(&oneWire);
Preferences prefs;
AlarmConfig config;
AlarmState state;
BufferedSample ringBuffer[BUFFER_SIZE];
uint8_t bufHead = 0, bufCount = 0;
bool pendingAck = false, pendingReset = false, lastDoorRaw = false, doorStable = false;
unsigned long lastDoorChangeMs = 0, lastSampleMs = 0, lastPersistMs = 0, lastAlarmPublishMs = 0;
unsigned long nextWifiAttempt = 0, nextMqttAttempt = 0, mqttBackoffMs = 1000;
float lastTempC = NAN;
String lastAlarmJson = "";
AlarmKind lastKind = ALARM_OK;
const char* TELEMETRY_TOPIC = "clinic/" DEVICE_ID "/telemetry";
const char* ALARM_TOPIC = "clinic/" DEVICE_ID "/alarm";
const char* STATUS_TOPIC = "clinic/" DEVICE_ID "/status";
const char* CMD_TOPIC = "clinic/" DEVICE_ID "/cmd";

void onMqttMessage(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  if (msg.indexOf("\"ack\"") >= 0) pendingAck = true;
  if (msg.indexOf("\"reset\"") >= 0) pendingReset = true;
}

bool readDoorOpen() {
  bool raw = digitalRead(DOOR_PIN) == HIGH;
  unsigned long now = millis();
  if (raw != lastDoorRaw) { lastDoorRaw = raw; lastDoorChangeMs = now; }
  if (now - lastDoorChangeMs >= DOOR_DEBOUNCE_MS) doorStable = raw;
  return doorStable;
}

long currentEpoch() {
  time_t now = time(nullptr);
  return now >= 1700000000 ? (long)now : 0L;
}

String telemetryJson(long epoch, float tempC, bool doorOpen, AlarmKind kind, int buffered) {
  float shown = isnan(tempC) ? -999.0f : tempC;
  char out[256];
  snprintf(out, sizeof(out), "{\"fw\":\"%s\",\"epoch\":%ld,\"temp_c\":%.2f,\"door_open\":%s,\"alarm\":\"%s\",\"min_c\":%.2f,\"max_c\":%.2f,\"excursion\":%s,\"tamper\":%s,\"buffered\":%d}",
           FIRMWARE_VERSION, epoch, shown, doorOpen ? "true" : "false", alarm_name(kind), state.min_seen_c, state.max_seen_c,
           state.excursion_active ? "true" : "false", state.tamper_latched ? "true" : "false", buffered);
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

void enqueueSample(long epoch, float tempC, bool doorOpen, AlarmKind kind) {
  BufferedSample sample = {epoch, tempC, doorOpen, (uint8_t)kind};
  if (bufCount < BUFFER_SIZE) {
    ringBuffer[(bufHead + bufCount) % BUFFER_SIZE] = sample;
    bufCount++;
  } else {
    ringBuffer[bufHead] = sample;
    bufHead = (bufHead + 1) % BUFFER_SIZE;
  }
}

void flushBuffer() {
  while (bufCount > 0 && mqtt.connected()) {
    BufferedSample &sample = ringBuffer[bufHead];
    String payload = telemetryJson(sample.epoch, sample.temp_c, sample.door_open, (AlarmKind)sample.alarm, bufCount);
    if (!mqtt.publish(TELEMETRY_TOPIC, payload.c_str())) break;
    bufHead = (bufHead + 1) % BUFFER_SIZE;
    bufCount--;
  }
}

void publishAlarm(bool force, float tempC) {
  if (!mqtt.connected()) return;
  String payload = alarmJson(state.kind, tempC);
  if (force || payload != lastAlarmJson || millis() - lastAlarmPublishMs >= 30000UL) {
    if (mqtt.publish(ALARM_TOPIC, payload.c_str(), true)) {
      lastAlarmJson = payload;
      lastAlarmPublishMs = millis();
    }
  }
}

void loadPersistedState() {
  prefs.begin("fridge", true);
  if (prefs.isKey("min_c")) {
    state.min_seen_c = prefs.getFloat("min_c", 0.0f);
    state.max_seen_c = prefs.getFloat("max_c", 0.0f);
    state.initialized = true;
  }
  state.excursion_active = prefs.getBool("exc", false);
  state.tamper_latched = prefs.getBool("tamper", false);
  prefs.end();
}

void savePersistedState() {
  prefs.begin("fridge", false);
  prefs.putFloat("min_c", state.min_seen_c);
  prefs.putFloat("max_c", state.max_seen_c);
  prefs.putBool("exc", state.excursion_active);
  prefs.putBool("tamper", state.tamper_latched);
  prefs.end();
  lastPersistMs = millis();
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
    mqtt.subscribe(CMD_TOPIC);
    flushBuffer();
    publishAlarm(true, lastTempC);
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
  loadPersistedState();
  sensors.begin();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(512);
  mqtt.setCallback(onMqttMessage);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  configTime(0, 0, "pool.ntp.org");
  lastDoorRaw = digitalRead(DOOR_PIN) == HIGH;
  doorStable = lastDoorRaw;
  lastDoorChangeMs = millis();
}

void loop() {
  maintainNetwork();
  mqtt.loop();
  unsigned long now = millis();
  if (now - lastSampleMs < SAMPLE_INTERVAL_MS) return;
  lastSampleMs = now;
  bool doorOpen = readDoorOpen();
  sensors.requestTemperatures();
  float tempC = sensors.getTempCByIndex(0);
  lastTempC = tempC;
  AlarmKind kind = alarm_update(state, config, tempC, doorOpen, now, pendingAck, pendingReset);
  pendingAck = false;
  pendingReset = false;
  long epoch = currentEpoch();
  enqueueSample(epoch, tempC, doorOpen, kind);
  if (mqtt.connected()) flushBuffer();
  publishAlarm(false, tempC);
  if (lastPersistMs == 0 || kind != lastKind || now - lastPersistMs >= PERSIST_INTERVAL_MS) {
    savePersistedState();
    lastKind = kind;
  }
  bool active = kind != ALARM_OK;
  digitalWrite(LED_PIN, active ? HIGH : LOW);
  bool steady = (kind == ALARM_HOT || kind == ALARM_COLD || kind == ALARM_SENSOR);
  bool buzzerOn = active && (steady || ((now / 1000UL) % 2UL == 0));
  digitalWrite(BUZZER_PIN, buzzerOn ? HIGH : LOW);
}
