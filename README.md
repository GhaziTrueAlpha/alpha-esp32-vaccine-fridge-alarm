# Cold-Chain Vaccine Fridge Alarm Node

> Small clinics lose vaccine potency when a fridge door is left ajar or a temperature excursion happens during a Wi-Fi outage. This ESP32 node samples a DS18B20 probe and debounced reed switch, escalates local alarms, latches tamper evidence, persists the excursion envelope in NVS, and buffers telemetry across MQTT reconnects with LWT status and retained alarm state.

**Stack:** IoT - ESP32 + MQTT

**Status:** v0.7.0 development checkpoint (2024-02-08)

## Recent checkpoints
- v0.2.0 (2022-04-24): Add Python alarm simulator and telemetry payload contract
- v0.3.0 (2022-05-01): tighten Add ESP32 firmware with Wi-Fi MQTT reconnect sensors and retained alarm implementation notes in DEVLOG
- v0.4.0 (2022-05-28): Add ESP32 firmware with Wi-Fi MQTT reconnect sensors and retained alarm
- v0.5.0 (2022-06-09): review Add contract tests for temperature excursion and door tamper implementation notes in DEVLOG
- v0.6.0 (2024-02-02): Add contract tests for temperature excursion and door tamper
- v0.7.0 (2024-02-08): expand Add offline fridge scenario demo runner implementation notes in DEVLOG

## Next milestone
- v0.8.0: Add offline fridge scenario demo runner
