# Cold-Chain Vaccine Fridge Alarm Node

> Small clinics lose vaccine potency when a fridge door is left ajar or a temperature excursion happens during a Wi-Fi outage. This ESP32 node samples a DS18B20 probe and debounced reed switch, escalates local alarms, latches tamper evidence, persists the excursion envelope in NVS, and buffers telemetry across MQTT reconnects with LWT status and retained alarm state.

**Stack:** IoT - ESP32 + MQTT

**Status:** v0.3.0 development checkpoint (2022-05-01)

## Recent checkpoints
- v0.1.0 (2020-01-07): Add ESP32 fridge secrets template and basic alarm state header
- v0.2.0 (2022-04-24): Add Python alarm simulator and telemetry payload contract
- v0.3.0 (2022-05-01): tighten Add ESP32 firmware with Wi-Fi MQTT reconnect sensors and retained alarm implementation notes in DEVLOG

## Next milestone
- v0.4.0: Add ESP32 firmware with Wi-Fi MQTT reconnect sensors and retained alarm
