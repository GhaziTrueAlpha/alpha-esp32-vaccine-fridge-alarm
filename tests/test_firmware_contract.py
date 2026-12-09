import pathlib
import sys
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from sim import alarm_sim

FW = ROOT / "firmware" / "vaccine_fridge_node"

class FirmwareContractTests(unittest.TestCase):
    def test_secrets_and_sim_versions_match_release(self):
        secrets = (FW / "secrets.example.h").read_text(encoding="utf-8")
        self.assertIn('#define FIRMWARE_VERSION "1.0.0"', secrets)
        self.assertEqual(alarm_sim.FIRMWARE_VERSION, "1.0.0")

    def test_firmware_contains_required_resilience_wiring(self):
        code = (FW / "vaccine_fridge_node.ino").read_text(encoding="utf-8")
        tokens = [
            "WiFi.begin(WIFI_SSID, WIFI_PASS)",
            "mqtt.connect(clientId.c_str()",
            "\"{\\\"online\\\":false}\"",
            "mqtt.publish(ALARM_TOPIC, payload.c_str(), true)",
            "prefs.putFloat(\"min_c\"",
            "enqueueSample(",
            "flushBuffer()",
            "DOOR_DEBOUNCE_MS",
            "mqttBackoffMs = min(",
            "alarm_update(state, config, tempC, doorOpen, now, pendingAck, pendingReset)",
            "mqtt.subscribe(CMD_TOPIC)",
        ]
        for token in tokens:
            self.assertIn(token, code)

    def test_header_and_sim_expose_matching_alarm_names_and_hardening(self):
        header = (FW / "alarm_core.h").read_text(encoding="utf-8")
        for name in alarm_sim.ALARM_NAMES:
            self.assertIn('"' + name + '"', header)
        for token in ("valid_low_c", "valid_high_c", "isnan(temp_c)", "ack_tamper", "reset_excursion"):
            self.assertIn(token, header)
