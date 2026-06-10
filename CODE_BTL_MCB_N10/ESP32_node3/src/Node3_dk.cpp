#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#define FAN_RELAY 27
#define LIGHT_RELAY 26

// Relay kích mức cao
#define RELAY_ON HIGH
#define RELAY_OFF LOW

#define ESPNOW_CHANNEL 11

typedef struct
{
  bool fan_state;
  bool light_state;
  char mode[10];
} ControlData;

ControlData controlData;

void onDataRecv(const uint8_t *mac, const uint8_t *incomingData, int len)
{
  memcpy(&controlData, incomingData, sizeof(controlData));

  Serial.println();
  Serial.println("===== NODE 3 RECEIVE CONTROL =====");

  Serial.print("Mode: ");
  Serial.println(controlData.mode);

  Serial.print("Fan: ");
  Serial.println(controlData.fan_state ? "ON" : "OFF");

  Serial.print("Light: ");
  Serial.println(controlData.light_state ? "ON" : "OFF");

  digitalWrite(FAN_RELAY, controlData.fan_state ? RELAY_ON : RELAY_OFF);
  digitalWrite(LIGHT_RELAY, controlData.light_state ? RELAY_ON : RELAY_OFF);
}

void setup()
{
  Serial.begin(115200);
  delay(1000);

  pinMode(FAN_RELAY, OUTPUT);
  pinMode(LIGHT_RELAY, OUTPUT);

  digitalWrite(FAN_RELAY, RELAY_OFF);
  digitalWrite(LIGHT_RELAY, RELAY_OFF);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(false);

  Serial.print("Node 3 MAC: ");
  Serial.println(WiFi.macAddress());

  Serial.print("ESP-NOW Channel: ");
  Serial.println(ESPNOW_CHANNEL);

  if (esp_now_init() != ESP_OK)
  {
    Serial.println("ESP-NOW init failed");
    return;
  }

  esp_now_register_recv_cb(onDataRecv);

  Serial.println("Node 3 Relay Ready");
}

void loop()
{
}