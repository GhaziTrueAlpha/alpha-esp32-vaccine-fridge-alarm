import json
import pathlib
import sys
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from sim.alarm_sim import AlarmConfig, AlarmState, telemetry_payload, update_alarm

class AlarmContractTests(unittest.TestCase):
    def test_high_excursion_latches_envelope(self):
        state = AlarmState()
        cfg = AlarmConfig()
        self.assertEqual(update_alarm(state, cfg, 4.0, False, 0), "ok")
        self.assertEqual(update_alarm(state, cfg, 9.6, False, 1000), "hot")
        self.assertTrue(state.excursion_active)
        self.assertEqual(state.min_seen_c, 4.0)
        self.assertEqual(state.max_seen_c, 9.6)
        self.assertEqual(update_alarm(state, cfg, 4.2, False, 2000), "ok")
        self.assertTrue(state.excursion_active)

    def test_door_grace_latches_tamper_and_ack_clears(self):
        state = AlarmState()
        cfg = AlarmConfig()
        self.assertEqual(update_alarm(state, cfg, 4.0, True, 0), "ok")
        self.assertEqual(update_alarm(state, cfg, 4.0, True, 119999), "ok")
        self.assertEqual(update_alarm(state, cfg, 4.0, True, 120000), "door")
        self.assertTrue(state.tamper_latched)
        self.assertEqual(update_alarm(state, cfg, 4.0, False, 125000), "tamper")
        update_alarm(state, cfg, 4.0, False, 126000, ack_tamper=True)
        self.assertFalse(state.tamper_latched)
        self.assertEqual(update_alarm(state, cfg, 4.0, False, 127000), "ok")

    def test_telemetry_payload_is_json_with_expected_keys(self):
        state = AlarmState()
        cfg = AlarmConfig()
        update_alarm(state, cfg, 4.0, False, 1000)
        payload = json.loads(telemetry_payload(state, 4.0, False, 1000, buffered=2))
        self.assertEqual(set(payload), {"fw", "epoch", "temp_c", "door_open", "alarm", "min_c", "max_c", "excursion", "tamper", "buffered"})
        self.assertEqual(payload["alarm"], "ok")
        self.assertEqual(payload["buffered"], 2)
