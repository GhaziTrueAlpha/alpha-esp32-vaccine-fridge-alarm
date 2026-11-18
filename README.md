# Cold-Chain Vaccine Fridge Alarm Node

> Small clinics lose vaccine potency when a fridge door is left ajar or a temperature excursion happens during a Wi-Fi outage. This ESP32 node samples a DS18B20 probe and debounced reed switch, escalates local alarms, latches tamper evidence, persists the excursion envelope in NVS, and buffers telemetry across MQTT reconnects with LWT status and retained alarm state.

**Stack:** IoT - ESP32 + MQTT

**Status:** v0.17.0 development checkpoint (2026-11-18)

## Recent checkpoints
- v0.12.0 (2026-08-15): Add cold excursion reset and simulation script tests
- v0.13.0 (2026-09-02): Harden firmware door debounce and NVS write throttling
- v0.14.0 (2026-10-20): Harden alarm core for sensor faults ack-while-ajar and envelope reset
- v0.15.0 (2026-10-22): tighten Add edge-contract tests for sensor fault reset and re-latched tamper implementation notes in DEVLOG
- v0.16.0 (2026-11-10): Add edge-contract tests for sensor fault reset and re-latched tamper
- v0.17.0 (2026-11-18): refine Add firmware wiring contract tests and bump release version implementation notes in DEVLOG

## Next milestone
- v1.0.0: Add firmware wiring contract tests and bump release version
