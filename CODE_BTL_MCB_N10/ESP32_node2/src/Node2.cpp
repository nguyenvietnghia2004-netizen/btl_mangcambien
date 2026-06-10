#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <Wire.h>
#include <BH1750.h>
#include <DHT.h>

#define NODE_ID 2

#define DHT_PIN 4
#define DHT_TYPE DHT22
#define SOIL_PIN 34
#define RAIN_PIN 35

// SỬA THEO WIFI CHANNEL NODE 0 IN RA
#define ESPNOW_CHANNEL 11

DHT dht(DHT_PIN, DHT_TYPE);
BH1750 lightMeter(0x23);

int SOIL_DRY = 4095;
int SOIL_WET = 1500;

typedef struct
{
    int node_id;
    unsigned long serial;
    float temp;
    float hum;
    int soil_raw;
    int soil_percent;
    int rain_raw;
    int rain_percent;
    float lux;
} SensorData;

SensorData dataSend;

// MAC NODE 0: 80:F3:DA:5D:62:F4
//uint8_t gatewayMac[] = {0x80, 0xF3, 0xDA, 0x5D, 0x62, 0xF4};

uint8_t gatewayMac[] = {
    0x30, 0xAE, 0xA4,
    0x00, 0xCB, 0x3C
};

void onDataSent(const uint8_t *mac_addr, esp_now_send_status_t status)
{
    Serial.print("ESP-NOW Send callback: ");
    Serial.println(status == ESP_NOW_SEND_SUCCESS ? "OK" : "FAIL");
}

void setup()
{
    Serial.begin(115200);
    delay(1000);

    dht.begin();

    Wire.begin(21, 22);

    if (lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE, 0x23, &Wire))
    {
        Serial.println("BH1750 OK");
    }
    else
    {
        Serial.println("BH1750 ERROR");
    }

    WiFi.mode(WIFI_STA);
    WiFi.disconnect();

    esp_wifi_set_promiscuous(true);
    esp_wifi_set_channel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE);
    esp_wifi_set_promiscuous(false);

    Serial.print("Node 2 MAC: ");
    Serial.println(WiFi.macAddress());

    Serial.print("ESP-NOW Channel: ");
    Serial.println(ESPNOW_CHANNEL);

    if (esp_now_init() != ESP_OK)
    {
        Serial.println("ESP-NOW init failed");
        return;
    }

    esp_now_register_send_cb(onDataSent);

    esp_now_peer_info_t peerInfo = {};
    memcpy(peerInfo.peer_addr, gatewayMac, 6);
    peerInfo.channel = ESPNOW_CHANNEL;
    peerInfo.encrypt = false;

    if (esp_now_add_peer(&peerInfo) != ESP_OK)
    {
        Serial.println("Add gateway peer failed");
        return;
    }

    dataSend.node_id = NODE_ID;
    dataSend.serial = 1;

    Serial.println("Node 2 ready");
}

void loop()
{
    dataSend.temp = dht.readTemperature();
    dataSend.hum = dht.readHumidity();

    if (isnan(dataSend.temp))
        dataSend.temp = -99;
    if (isnan(dataSend.hum))
        dataSend.hum = -99;

    dataSend.soil_raw = analogRead(SOIL_PIN);
    dataSend.soil_percent = map(dataSend.soil_raw, SOIL_DRY, SOIL_WET, 0, 100);
    dataSend.soil_percent = constrain(dataSend.soil_percent, 0, 100);

    dataSend.rain_raw = analogRead(RAIN_PIN);
    dataSend.rain_percent = map(dataSend.rain_raw, 4095, 0, 0, 100);
    dataSend.rain_percent = constrain(dataSend.rain_percent, 0, 100);

    dataSend.lux = lightMeter.readLightLevel();

    Serial.println("===== NODE 2 =====");
    Serial.print("Temp: ");
    Serial.println(dataSend.temp);
    Serial.print("Hum: ");
    Serial.println(dataSend.hum);
    Serial.print("Soil raw: ");
    Serial.println(dataSend.soil_raw);
    Serial.print("Soil: ");
    Serial.print(dataSend.soil_percent);
    Serial.println("%");
    Serial.print("Rain raw: ");
    Serial.println(dataSend.rain_raw);
    Serial.print("Rain: ");
    Serial.print(dataSend.rain_percent);
    Serial.println("%");
    Serial.print("Lux: ");
    Serial.println(dataSend.lux);
    Serial.print("Serial: ");
    Serial.println(dataSend.serial);

    esp_err_t result = esp_now_send(
        gatewayMac,
        (uint8_t *)&dataSend,
        sizeof(dataSend));

    Serial.print("esp_now_send result: ");
    Serial.println(result == ESP_OK ? "OK" : "ERROR");

    dataSend.serial++;

    delay(5000);
}