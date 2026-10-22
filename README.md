# Cold-Chain Vaccine Fridge Alarm Node

> Small clinics lose vaccine potency when a fridge door is left ajar or a temperature excursion happens during a Wi-Fi outage. This ESP32 node samples a DS18B20 probe and debounced reed switch, escalates local alarms, latches tamper evidence, persists the excursion envelope in NVS, and buffers telemetry across MQTT reconnects with LWT status and retained alarm state.

**Stack:** IoT - ESP32 + MQTT

**Status:** v0.15.0 development checkpoint (2026-10-22)

## Recent checkpoints
- v0.10.0 (2026-03-21): Add door ack and reset contract tests
- v0.11.0 (2026-03-27): refine Add cold excursion reset and simulation script tests implementation notes in DEVLOG
- v0.12.0 (2026-08-15): Add cold excursion reset and simulation script tests
- v0.13.0 (2026-09-02): Harden firmware door debounce and NVS write throttling
- v0.14.0 (2026-10-20): Harden alarm core for sensor faults ack-while-ajar and envelope reset
- v0.15.0 (2026-10-22): tighten Add edge-contract tests for sensor fault reset and re-latched tamper implementation notes in DEVLOG

## Next milestone
- v0.16.0: Add edge-contract tests for sensor fault reset and re-latched tamper
