// Receiver node: gets a card UID over ESP-NOW and shows the access result.
// Requires Arduino-ESP32 core 3.x.
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <LiquidCrystal.h>
#include "secrets.h"

// LCD pins: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(14, 27, 26, 25, 33, 32);

const int RED_PIN = 15, GREEN_PIN = 2, BLUE_PIN = 4;
const uint8_t WIFI_CHANNEL = 1;  // must match the sender
const int MAX_TRIES = 3;

struct Card { char uid[21]; };
QueueHandle_t cardQueue;
int wrongTries = 0;

void setLED(int r, int g, int b) {
  analogWrite(RED_PIN, r);
  analogWrite(GREEN_PIN, g);
  analogWrite(BLUE_PIN, b);
}

void showMessage(const String &line1, const String &line2 = "") {
  lcd.clear();
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

void goIdle() {
  setLED(0, 0, 255);
  showMessage("    Scan ID");
}

void intrusionAlert() {
  showMessage("!! INTRUSION !!", "   ALERT !!!");
  for (int i = 0; i < 10; i++) {
    setLED(255, 0, 0); delay(100);
    setLED(0, 0, 0);   delay(100);
  }
  wrongTries = 0;
}

void handleUID(const String &uid) {
  if (uid == AUTHORIZED_UID) {
    wrongTries = 0;
    setLED(0, 255, 0);
    showMessage("  Authorized", " Welcome Runit");
    delay(2000);
  } else {
    wrongTries++;
    setLED(255, 0, 0);
    String title = (uid == BLOCKED_UID) ? " Unauthorized" : " Unknown Card";
    if (wrongTries >= MAX_TRIES) {
      showMessage(title, " No tries left");
      delay(800);
      intrusionAlert();
    } else {
      showMessage(title, "Tries left: " + String(MAX_TRIES - wrongTries));
      delay(1500);
    }
  }
  goIdle();
}

// Runs in the Wi-Fi task, so only copy the data and return quickly.
void onDataReceive(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (memcmp(info->src_addr, SENDER_MAC, 6) != 0) {
    const uint8_t *m = info->src_addr;
    Serial.printf("Ignored sender %02X:%02X:%02X:%02X:%02X:%02X\n",
                  m[0], m[1], m[2], m[3], m[4], m[5]);
    return;
  }
  Card card = {};
  memcpy(card.uid, data, min(len, (int)sizeof(card.uid) - 1));
  xQueueSend(cardQueue, &card, 0);
}

void setup() {
  Serial.begin(115200);
  cardQueue = xQueueCreate(1, sizeof(Card));

  lcd.begin(16, 2);
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);

  WiFi.mode(WIFI_STA);
  delay(500);
  esp_wifi_set_channel(WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE);
  Serial.println("Receiver MAC: " + WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    showMessage("ESP-NOW failed");
    Serial.println("ERROR: ESP-NOW init failed");
    while (true) delay(1000);
  }
  esp_now_register_recv_cb(onDataReceive);
  goIdle();
}

void loop() {
  Card card;
  if (xQueueReceive(cardQueue, &card, portMAX_DELAY) == pdTRUE) {
    handleUID(String(card.uid));
    xQueueReset(cardQueue);  // drop scans made while the result was showing
  }
}
