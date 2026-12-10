// Sender node: reads a card UID with an MFRC522 and sends it over ESP-NOW.
// Requires Arduino-ESP32 core 3.x and the MFRC522 library.
#include <SPI.h>
#include <MFRC522.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include "secrets.h"

const int SS_PIN = 21, RST_PIN = 22;
const uint8_t WIFI_CHANNEL = 1;  // must match the receiver
const unsigned long RFID_COOLDOWN_MS = 3000;

MFRC522 rfid(SS_PIN, RST_PIN);
unsigned long lastScanTime = 0;

// The send callback signature changed in core 3.3.
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 3, 0)
void onDataSent(const wifi_tx_info_t *info, esp_now_send_status_t status) {
#else
void onDataSent(const uint8_t *mac, esp_now_send_status_t status) {
#endif
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Send OK" : "Send failed");
}

void halt(const char *message) {
  Serial.println(message);
  while (true) delay(1000);
}

void setup() {
  Serial.begin(115200);
  delay(2000);

  SPI.begin();
  rfid.PCD_Init();

  WiFi.mode(WIFI_STA);
  delay(500);
  esp_wifi_set_channel(WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE);
  Serial.println("Sender MAC: " + WiFi.macAddress());

  if (esp_now_init() != ESP_OK) halt("ERROR: ESP-NOW init failed");
  esp_now_register_send_cb(onDataSent);

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, RECEIVER_MAC, 6);
  if (esp_now_add_peer(&peer) != ESP_OK) halt("ERROR: could not add peer");

  Serial.println("Ready to scan");
}

void loop() {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;

  if (millis() - lastScanTime >= RFID_COOLDOWN_MS) {
    String uid;
    for (byte i = 0; i < rfid.uid.size; i++) {
      char hex[3];
      snprintf(hex, sizeof(hex), "%02x", rfid.uid.uidByte[i]);  // keeps leading zeros
      uid += hex;
    }
    Serial.println("UID: " + uid);
    if (esp_now_send(RECEIVER_MAC, (const uint8_t *)uid.c_str(), uid.length()) != ESP_OK) {
      Serial.println("Send error");
    }
    lastScanTime = millis();
  }
  rfid.PICC_HaltA();
}
