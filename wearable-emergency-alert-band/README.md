# IoT-Based Wearable Emergency Alert Band (ESP32 + GPS + Blynk)

Capstone project (CPG 79), Thapar Institute of Engineering and Technology, Patiala.
Guide: Dr. Sumit Kumar Varshney, CSED.

A low-cost wearable that sends an emergency push notification to a guardian with a
Google Maps link when the wearer presses and holds a single button. If GPS has no
valid fix (e.g. indoors), the alert is still sent and states that location is unavailable.

## Features
- Software debouncing (50 ms) with 1 s minimum hold time to filter accidental presses
- 30 s re-trigger lockout to prevent notification flooding
- GPS parsing with TinyGPS++ and fix-age check (10 s)
- Fail-operational alerting: alert is always sent, only its content changes
- Blynk datastreams V0-V3 and `emergency_alert` event for the guardian app

## Hardware
| Part | Notes |
|---|---|
| ESP32 DevKit | Main controller |
| u-blox NEO-6M GPS | UART2: GPS TX -> GPIO16, GPS RX -> GPIO17, 9600 baud |
| Push button | GPIO4 to GND, internal pull-up |
| LED / buzzer | GPIO2 / GPIO15 |
| 3.7 V Li-ion + TP4056 + MT3608 | Charging and 5 V boost |

Approximate cost: INR 1850.

## Blynk setup
Create a template named "Emergency Band" with datastreams:
V0 Latitude (double), V1 Longitude (double), V2 Map link (string), V3 Status (string),
and an event named `emergency_alert` with push notification enabled.

## Build and flash
1. Install Arduino IDE 2.x with the ESP32 board package.
2. Install libraries: **Blynk** and **TinyGPSPlus**.
3. Copy `firmware/emergency_band/secrets.h.example` to `secrets.h` and fill in your values.
4. Select board "ESP32 Dev Module" and upload `emergency_band.ino`.

## Results (prototype)
Debounce accuracy 100 % (50/50), average end-to-end latency 2.8 s, open-sky position
error about 3.1 m, alert success rate 97.5 %, runtime about 6.5 h on 1500 mAh.
See the project report in `docs/` for full details.

## Limitations and future work
Wi-Fi dependence, limited battery life, no offline queueing or guardian acknowledgement.
Planned: GSM/LTE-M fallback, deep sleep, custom PCB, fall detection.

## Team
Keshav Garg, Pratham Garg, Nikhil Singla, Abhinandan Singla, Abhishek Goyal
