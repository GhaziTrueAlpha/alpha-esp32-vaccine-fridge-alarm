# Cold-Chain Vaccine Fridge Alarm Node

> Small clinics lose vaccine potency when a fridge door is left ajar or a temperature excursion happens during a Wi-Fi outage. This ESP32 node samples a DS18B20 probe and debounced reed switch, escalates local alarms, latches tamper evidence, persists the excursion envelope in NVS, and buffers telemetry across MQTT reconnects with LWT status and retained alarm state.

**Stack:** IoT - ESP32 + MQTT

**Status:** v0.11.0 development checkpoint (2026-03-27)

## Recent checkpoints
- v0.6.0 (2024-02-02): Add contract tests for temperature excursion and door tamper
- v0.7.0 (2024-02-08): expand Add offline fridge scenario demo runner implementation notes in DEVLOG
- v0.8.0 (2024-04-08): Add offline fridge scenario demo runner
- v0.9.0 (2025-02-08): Add command handling NVS persistence and offline ring buffer firmware
- v0.10.0 (2026-03-21): Add door ack and reset contract tests
- v0.11.0 (2026-03-27): refine Add cold excursion reset and simulation script tests implementation notes in DEVLOG

## Next milestone
- v0.12.0: Add cold excursion reset and simulation script tests
