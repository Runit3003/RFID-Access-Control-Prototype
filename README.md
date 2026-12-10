# ESP32 RFID Access Control

A two-node access-control prototype. One ESP32 reads RFID cards and sends the
card ID over ESP-NOW. A second ESP32 checks it and shows the result.

## Features
- Green LED and welcome message for the authorised card
- Red LED and remaining tries for other cards
- Intrusion alert after three failed attempts

## Hardware
2 × ESP32, MFRC522 reader, 16×2 LCD, RGB LED (common cathode) with resistors.

## Wiring
**Sender (MFRC522, powered from 3.3 V)**

| MFRC522 | SDA/SS | SCK | MOSI | MISO | RST |
|---|---|---|---|---|---|
| GPIO | 21 | 18 | 23 | 19 | 22 |

**Receiver (LCD RW to GND)**

| Signal | RS | E | D4 | D5 | D6 | D7 | Red | Green | Blue |
|---|---|---|---|---|---|---|---|---|---|
| GPIO | 14 | 27 | 26 | 25 | 33 | 32 | 15 | 2 | 4 |

## Setup
1. Install Arduino-ESP32 core 3.x and the MFRC522 library.
2. In both `sender/` and `receiver/`, copy `secrets.example.h` to `secrets.h`.
3. Enter each board's peer MAC address (both boards print theirs at boot)
   and your card UIDs.
4. Upload the sketches and open the Serial Monitor at 115200 baud.

## Security limitations
This is a learning prototype, not a secure lock.
- Card UIDs can be cloned.
- ESP-NOW traffic here is unencrypted, so it can be captured and replayed.
- The MAC check can be bypassed by spoofing.
- The failed-attempt counter resets after the alert and on reboot.
