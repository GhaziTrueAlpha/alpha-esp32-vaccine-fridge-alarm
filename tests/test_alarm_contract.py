import json
import pathlib
import sys
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from sim.alarm_sim import (ALARM_NAMES, FIRMWARE_VERSION, AlarmConfig, AlarmState,
                           simulate, telemetry_payload, update_alarm)
from sim.run_demo import run_demo

class AlarmContractTests(unittest.TestCase):
    def test_excursions_latch_envelope_and_reset(self):
        state = AlarmState()
        cfg = AlarmConfig()
        self.assertEqual(update_alarm(state, cfg, 4.0, False, 0), "ok")
        self.assertEqual(update_alarm(state, cfg, 9.6, False, 1000), "hot")
        self.assertEqual(update_alarm(state, cfg, 1.1, False, 2000), "cold")
        self.assertTrue(state.excursion_active)
        self.assertEqual((state.min_seen_c, state.max_seen_c), (1.1, 9.6))
        self.assertEqual(update_alarm(state, cfg, 5.0, False, 3000, reset_excursion=True), "ok")
        self.assertFalse(state.excursion_active)
        self.assertEqual((state.min_seen_c, state.max_seen_c), (5.0, 5.0))

    def test_door_grace_and_ack_while_ajar_relatches(self):
        state = AlarmState()
        cfg = AlarmConfig()
        self.assertEqual(update_alarm(state, cfg, 4.0, True, 0), "ok")
        self.assertEqual(update_alarm(state, cfg, 4.0, True, 119999), "ok")
        self.assertEqual(update_alarm(state, cfg, 4.0, True, 120000), "door")
        self.assertTrue(state.tamper_latched)
        self.assertEqual(update_alarm(state, cfg, 4.0, True, 121000, ack_tamper=True), "door")
        self.assertTrue(state.tamper_latched)
        self.assertEqual(update_alarm(state, cfg, 4.0, False, 125000), "tamper")
        self.assertEqual(update_alarm(state, cfg, 4.0, False, 126000, ack_tamper=True), "ok")
        self.assertFalse(state.tamper_latched)

    def test_sensor_fault_does_not_corrupt_envelope(self):
        state = AlarmState()
        cfg = AlarmConfig()
        update_alarm(state, cfg, 4.0, False, 0)
        update_alarm(state, cfg, 9.0, False, 1000)
        for index, bad in enumerate((None, float("nan"), -100.0, 200.0)):
            self.assertEqual(update_alarm(state, cfg, bad, False, 2000 + index * 1000), "sensor")
            self.assertEqual((state.min_seen_c, state.max_seen_c), (4.0, 9.0))
            self.assertTrue(state.excursion_active)

    def test_payload_and_demo_contract(self):
        state = AlarmState()
        cfg = AlarmConfig()
        update_alarm(state, cfg, 4.0, False, 1000)
        payload = json.loads(telemetry_payload(state, 4.0, False, 1000, buffered=2))
        self.assertEqual(set(payload), {"fw", "epoch", "temp_c", "door_open", "alarm", "min_c", "max_c", "excursion", "tamper", "buffered"})
        self.assertEqual(payload["buffered"], 2)
        self.assertIn(payload["alarm"], ALARM_NAMES)
        self.assertEqual(payload["fw"], FIRMWARE_VERSION)
        self.assertEqual(json.loads(telemetry_payload(state, float("nan"), False, 1000))["temp_c"], -999.0)
        outputs, demo_payload = run_demo()
        self.assertEqual(outputs[1][1], "hot")
        self.assertEqual(json.loads(demo_payload)["excursion"], True)

    def test_simulate_script_with_reset(self):
        state, outputs = simulate([{"now_ms": 0, "temp_c": 4.0}, {"now_ms": 1000, "temp_c": 10.0},
                                   {"now_ms": 2000, "temp_c": 4.0, "reset": True}])
        self.assertEqual([o["alarm"] for o in outputs], ["ok", "hot", "ok"])
        self.assertFalse(state.excursion_active)
        self.assertEqual((state.min_seen_c, state.max_seen_c), (4.0, 4.0))
