#pragma once
#include <math.h>

enum AlarmKind { ALARM_OK = 0, ALARM_COLD, ALARM_HOT, ALARM_DOOR, ALARM_TAMPER, ALARM_SENSOR };

struct AlarmConfig {
  float min_c = 2.0f;
  float max_c = 8.0f;
  unsigned long door_grace_ms = 120000UL;
  float valid_low_c = -40.0f;
  float valid_high_c = 125.0f;
};

struct AlarmState {
  AlarmKind kind = ALARM_OK;
  float min_seen_c = 0.0f;
  float max_seen_c = 0.0f;
  bool initialized = false;
  bool excursion_active = false;
  bool tamper_latched = false;
  bool door_open = false;
  unsigned long door_opened_ms = 0;
};

inline const char* alarm_name(AlarmKind kind) {
  switch (kind) {
    case ALARM_COLD: return "cold";
    case ALARM_HOT: return "hot";
    case ALARM_DOOR: return "door";
    case ALARM_TAMPER: return "tamper";
    case ALARM_SENSOR: return "sensor";
    default: return "ok";
  }
}

inline AlarmKind alarm_update(AlarmState &state, const AlarmConfig &cfg, float temp_c, bool door_open,
                              unsigned long now_ms, bool ack_tamper = false, bool reset_excursion = false) {
  if (ack_tamper) state.tamper_latched = false;
  if (reset_excursion) {
    state.excursion_active = false;
    state.initialized = false;
  }
  if (door_open) {
    if (!state.door_open) {
      state.door_open = true;
      state.door_opened_ms = now_ms;
    }
    if (now_ms - state.door_opened_ms >= cfg.door_grace_ms) state.tamper_latched = true;
  } else {
    state.door_open = false;
    state.door_opened_ms = 0;
  }
  if (isnan(temp_c) || temp_c < cfg.valid_low_c || temp_c > cfg.valid_high_c) {
    state.kind = ALARM_SENSOR;
    return state.kind;
  }
  if (!state.initialized) {
    state.min_seen_c = temp_c;
    state.max_seen_c = temp_c;
    state.initialized = true;
  } else {
    if (temp_c < state.min_seen_c) state.min_seen_c = temp_c;
    if (temp_c > state.max_seen_c) state.max_seen_c = temp_c;
  }
  if (temp_c < cfg.min_c || temp_c > cfg.max_c) state.excursion_active = true;
  if (temp_c > cfg.max_c) state.kind = ALARM_HOT;
  else if (temp_c < cfg.min_c) state.kind = ALARM_COLD;
  else if (state.door_open && now_ms - state.door_opened_ms >= cfg.door_grace_ms) state.kind = ALARM_DOOR;
  else if (state.tamper_latched) state.kind = ALARM_TAMPER;
  else state.kind = ALARM_OK;
  return state.kind;
}
