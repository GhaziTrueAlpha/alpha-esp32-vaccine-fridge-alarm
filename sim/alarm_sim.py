"""Python mirror of the fridge alarm state machine and MQTT payloads."""
import json
import math
from dataclasses import dataclass

FIRMWARE_VERSION = "1.0.0"
ALARM_NAMES = ("ok", "cold", "hot", "door", "tamper", "sensor")

@dataclass
class AlarmConfig:
    min_c: float = 2.0
    max_c: float = 8.0
    door_grace_ms: int = 120000
    valid_low_c: float = -40.0
    valid_high_c: float = 125.0

@dataclass
class AlarmState:
    kind: str = "ok"
    min_seen_c: float = 0.0
    max_seen_c: float = 0.0
    initialized: bool = False
    excursion_active: bool = False
    tamper_latched: bool = False
    door_open: bool = False
    door_opened_ms: int = 0

def update_alarm(state, cfg, temp_c, door_open, now_ms, ack_tamper=False, reset_excursion=False):
    if ack_tamper:
        state.tamper_latched = False
    if reset_excursion:
        state.excursion_active = False
        state.initialized = False
    if door_open:
        if not state.door_open:
            state.door_open = True
            state.door_opened_ms = now_ms
        if now_ms - state.door_opened_ms >= cfg.door_grace_ms:
            state.tamper_latched = True
    else:
        state.door_open = False
        state.door_opened_ms = 0
    if temp_c is None or not math.isfinite(temp_c) or temp_c < cfg.valid_low_c or temp_c > cfg.valid_high_c:
        state.kind = "sensor"
        return state.kind
    if not state.initialized:
        state.min_seen_c = temp_c
        state.max_seen_c = temp_c
        state.initialized = True
    else:
        state.min_seen_c = min(state.min_seen_c, temp_c)
        state.max_seen_c = max(state.max_seen_c, temp_c)
    if temp_c < cfg.min_c or temp_c > cfg.max_c:
        state.excursion_active = True
    if temp_c > cfg.max_c:
        state.kind = "hot"
    elif temp_c < cfg.min_c:
        state.kind = "cold"
    elif state.door_open and now_ms - state.door_opened_ms >= cfg.door_grace_ms:
        state.kind = "door"
    elif state.tamper_latched:
        state.kind = "tamper"
    else:
        state.kind = "ok"
    return state.kind

def telemetry_payload(state, temp_c, door_open, epoch, buffered=0, firmware_version=FIRMWARE_VERSION):
    valid = temp_c is not None and math.isfinite(temp_c)
    return json.dumps({
        "fw": firmware_version, "epoch": int(epoch), "temp_c": round(float(temp_c), 2) if valid else -999.0,
        "door_open": bool(door_open), "alarm": state.kind,
        "min_c": round(state.min_seen_c, 2) if state.initialized else None,
        "max_c": round(state.max_seen_c, 2) if state.initialized else None,
        "excursion": bool(state.excursion_active), "tamper": bool(state.tamper_latched),
        "buffered": int(buffered)}, sort_keys=True)

def simulate(script, cfg=None):
    cfg = cfg or AlarmConfig()
    state = AlarmState()
    outputs = []
    for step in script:
        kind = update_alarm(state, cfg, step["temp_c"], bool(step.get("door_open", False)),
                            int(step["now_ms"]), ack_tamper=bool(step.get("ack", False)),
                            reset_excursion=bool(step.get("reset", False)))
        outputs.append({"now_ms": int(step["now_ms"]), "alarm": kind,
                        "excursion": state.excursion_active, "tamper": state.tamper_latched,
                        "min_c": state.min_seen_c, "max_c": state.max_seen_c})
    return state, outputs
