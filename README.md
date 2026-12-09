# Cold-Chain Vaccine Fridge Alarm Node

Small clinics lose vaccine potency when a fridge door is left ajar or a temperature excursion happens during a Wi-Fi outage. This ESP32 node samples a DS18B20 probe and debounced reed switch, escalates local alarms, latches tamper evidence, persists the excursion envelope in NVS, and buffers telemetry across MQTT reconnects with LWT status and retained alarm state.

**Stack:** IoT - ESP32 + MQTT  
**Edition:** Public  
**Maintainer:** Alpha Insiders

## Features
- Debounced door-open grace timer with tamper latch and MQTT ack/reset commands
- NVS-persisted min/max excursion envelope and tamper state with throttled writes
- LWT online/offline status, retained alarm topic, exponential reconnect backoff, and offline ring buffer
- Python contract simulator and host tests for excursions, tamper, sensor faults, and firmware wiring

## Quick start
```bash
Copy firmware/vaccine_fridge_node to the Arduino IDE, copy secrets.example.h to secrets.h with Wi-Fi and MQTT credentials, select an ESP32 board, and flash. Publish JSON commands such as {"cmd":"ack"} or {"cmd":"reset"} on clinic/DEVICE_ID/cmd. Offline: python sim/run_demo.py and python -m unittest discover -s tests.
```

## Project layout
- `CHANGELOG.md`
- `LICENSE`
- `README.md`
- `VERSION`
- `docs/DEVLOG.md`
- `firmware/vaccine_fridge_node/alarm_core.h`
- `firmware/vaccine_fridge_node/secrets.example.h`
- `firmware/vaccine_fridge_node/vaccine_fridge_node.ino`
- `sim/__init__.py`
- `sim/alarm_sim.py`
- `sim/run_demo.py`
- `tests/test_alarm_contract.py`
- `tests/test_firmware_contract.py`

## Versioning
This repository follows a versioned commit timeline: each commit in the history records a concrete milestone, starting from 0.1.0 up to v1.0.0. See `CHANGELOG.md` for the full release timeline.

## License
MIT © 2026 Alpha Insiders
