"""Run a fridge scenario through the Python contract simulator."""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from sim.alarm_sim import AlarmConfig, AlarmState, telemetry_payload, update_alarm

def run_demo():
    cfg = AlarmConfig()
    state = AlarmState()
    script = [
        {"now_ms": 0, "temp_c": 4.0, "door_open": False},
        {"now_ms": 60000, "temp_c": 9.6, "door_open": False},
        {"now_ms": 120000, "temp_c": 4.2, "door_open": False},
        {"now_ms": 180000, "temp_c": 4.0, "door_open": True},
        {"now_ms": 310000, "temp_c": 4.1, "door_open": True},
        {"now_ms": 320000, "temp_c": 4.0, "door_open": False},
        {"now_ms": 330000, "temp_c": 4.0, "door_open": False, "ack": True},
    ]
    outputs = []
    for step in script:
        kind = update_alarm(state, cfg, step["temp_c"], step["door_open"], step["now_ms"],
                            ack_tamper=step.get("ack", False))
        outputs.append((step["now_ms"], kind, state.excursion_active, state.tamper_latched))
    return outputs, telemetry_payload(state, 4.0, False, 330000)

if __name__ == "__main__":
    outputs, payload = run_demo()
    for row in outputs:
        print(row)
    print(payload)
