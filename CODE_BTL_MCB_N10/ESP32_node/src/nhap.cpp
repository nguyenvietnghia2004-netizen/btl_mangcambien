// #include <Arduino.h>
// #include <WiFi.h>
// #include <esp_now.h>
// #include <HTTPClient.h>
// #include <Wire.h>
// #include <LiquidCrystal_I2C.h>
// #include <time.h>

// // ================= WIFI + SERVER =================
// const char *ssid = "Xuong";
// const char *password = "68686868";

// String SERVER = "http://192.168.1.33:3000";

// // ================= LCD =================
// LiquidCrystal_I2C lcd1(0x26, 16, 2);
// LiquidCrystal_I2C lcd2(0x27, 16, 2);

// // ================= AUTO RULE =================
// #define TEMP_FAN_ON 30.0
// #define HUM_FAN_ON 80.0
// #define LUX_LIGHT_ON 200.0

// // ================= DATA STRUCT =================
// typedef struct
// {
//     int node_id;
//     unsigned long serial;
//     float temp;
//     float hum;
//     int soil_raw;
//     int soil_percent;
//     int rain_raw;
//     int rain_percent;
//     float lux;
// } SensorData;

// typedef struct
// {
//     bool fan_state;
//     bool light_state;
//     char mode[10];
// } ControlData;

// SensorData node1Data;
// SensorData node2Data;
// SensorData pendingData;

// volatile bool hasPendingData = false;

// ControlData controlData;

// bool fanState = false;
// bool lightState = false;

// String currentMode = "auto";

// // ================= MAC NODE 3 =================
// uint8_t node3Mac[] = {0x70, 0x4B, 0xCA, 0x6E, 0xCF, 0x9C};

// // ================= TIME =================
// String getTimeString()
// {
//     struct tm timeinfo;

//     if (!getLocalTime(&timeinfo, 1000))
//     {
//         return "unknown";
//     }

//     char buffer[25];
//     strftime(buffer, sizeof(buffer), "%d-%m-%Y %H:%M:%S", &timeinfo);
//     return String(buffer);
// }

// // ================= LCD DISPLAY =================
// void displayLCD1()
// {
//     lcd1.clear();

//     lcd1.setCursor(0, 0);
//     lcd1.print("N1 T:");
//     lcd1.print(node1Data.temp, 1);
//     lcd1.print(" H:");
//     lcd1.print(node1Data.hum, 0);

//     lcd1.setCursor(0, 1);
//     lcd1.print("S:");
//     lcd1.print(node1Data.soil_percent);
//     lcd1.print("% R:");
//     lcd1.print(node1Data.rain_percent);
//     lcd1.print("%");
// }

// void displayLCD2()
// {
//     lcd2.clear();

//     lcd2.setCursor(0, 0);
//     lcd2.print("N2 T:");
//     lcd2.print(node2Data.temp, 1);
//     lcd2.print(" H:");
//     lcd2.print(node2Data.hum, 0);

//     lcd2.setCursor(0, 1);
//     lcd2.print("S:");
//     lcd2.print(node2Data.soil_percent);
//     lcd2.print("% R:");
//     lcd2.print(node2Data.rain_percent);
//     lcd2.print("%");
// }

// // ================= WIFI =================
// void connectWiFi()
// {
//     WiFi.mode(WIFI_AP_STA);
//     WiFi.begin(ssid, password);

//     Serial.print("Connecting WiFi");

//     int retry = 0;
//     while (WiFi.status() != WL_CONNECTED && retry < 40)
//     {
//         delay(500);
//         Serial.print(".");
//         retry++;
//     }

//     Serial.println();

//     if (WiFi.status() == WL_CONNECTED)
//     {
//         Serial.println("WiFi connected");
//         Serial.print("WiFi IP: ");
//         Serial.println(WiFi.localIP());

//         Serial.print("WiFi Channel: ");
//         Serial.println(WiFi.channel());

//         Serial.print("Node 0 MAC: ");
//         Serial.println(WiFi.macAddress());
//     }
//     else
//     {
//         Serial.println("WiFi connect failed");
//     }
// }

// void checkWiFiReconnect()
// {
//     if (WiFi.status() != WL_CONNECTED)
//     {
//         Serial.println("WiFi lost, reconnecting...");
//         WiFi.disconnect();
//         delay(500);
//         WiFi.begin(ssid, password);
//     }
// }

// // ================= TEST SERVER =================
// void testServerConnection()
// {
//     if (WiFi.status() != WL_CONNECTED)
//     {
//         Serial.println("Cannot test server: WiFi not connected");
//         return;
//     }

//     HTTPClient http;
//     String url = SERVER + "/api/control";

//     Serial.println();
//     Serial.println("===== TEST SERVER =====");
//     Serial.print("GET: ");
//     Serial.println(url);

//     http.setTimeout(5000);
//     http.begin(url);
//     http.addHeader("Connection", "close");

//     int code = http.GET();

//     Serial.print("HTTP GET test code: ");
//     Serial.println(code);

//     if (code > 0)
//     {
//         String payload = http.getString();
//         Serial.print("Server response: ");
//         Serial.println(payload);
//     }
//     else
//     {
//         Serial.print("HTTP error: ");
//         Serial.println(http.errorToString(code));
//     }

//     http.end();
// }

// // ================= SEND CONTROL TO NODE 3 =================
// void sendControlToNode3()
// {
//     controlData.fan_state = fanState;
//     controlData.light_state = lightState;

//     currentMode.toCharArray(controlData.mode, sizeof(controlData.mode));

//     esp_err_t result = esp_now_send(
//         node3Mac,
//         (uint8_t *)&controlData,
//         sizeof(controlData));

//     Serial.println();
//     Serial.println("===== SEND CONTROL NODE 3 =====");

//     Serial.print("Mode: ");
//     Serial.println(currentMode);

//     Serial.print("Fan: ");
//     Serial.println(fanState ? "ON" : "OFF");

//     Serial.print("Light: ");
//     Serial.println(lightState ? "ON" : "OFF");

//     Serial.print("esp_now_send result: ");
//     Serial.println(result == ESP_OK ? "OK" : "ERROR");
// }

// // ================= AUTO CONTROL FROM NODE 1 =================
// void autoControlFromNode1()
// {
//     if (currentMode != "auto")
//     {
//         return;
//     }

//     bool newFanState = false;
//     bool newLightState = false;

//     if (node1Data.temp >= TEMP_FAN_ON || node1Data.hum >= HUM_FAN_ON)
//     {
//         newFanState = true;
//     }

//     if (node1Data.lux < LUX_LIGHT_ON)
//     {
//         newLightState = true;
//     }

//     fanState = newFanState;
//     lightState = newLightState;

//     // Cứ nhận Node 1 là gửi sang Node 3
//     sendControlToNode3();
// }

// // ================= HTTP POST SENSOR =================
// void postSensorToWeb(SensorData d)
// {
//     if (WiFi.status() != WL_CONNECTED)
//     {
//         Serial.println("WiFi disconnected, cannot POST");
//         return;
//     }

//     HTTPClient http;
//     String url = SERVER + "/api/sensor";

//     String json = "{";
//     json += "\"gateway\":\"node_0\",";
//     json += "\"source_node\":" + String(d.node_id) + ",";
//     json += "\"temp\":" + String(d.temp, 1) + ",";
//     json += "\"hum\":" + String(d.hum, 1) + ",";
//     json += "\"soil_raw\":" + String(d.soil_raw) + ",";
//     json += "\"soil_percent\":" + String(d.soil_percent) + ",";
//     json += "\"rain_raw\":" + String(d.rain_raw) + ",";
//     json += "\"rain_percent\":" + String(d.rain_percent) + ",";
//     json += "\"lux\":" + String(d.lux, 1) + ",";
//     json += "\"msg_serial\":" + String(d.serial) + ",";
//     json += "\"fan\":" + String(fanState ? "1" : "0") + ",";
//     json += "\"light\":" + String(lightState ? "1" : "0") + ",";
//     json += "\"mode\":\"" + currentMode + "\",";
//     json += "\"time\":\"" + getTimeString() + "\"";
//     json += "}";

//     Serial.println();
//     Serial.println("===== POST SENSOR WEB =====");
//     Serial.print("URL: ");
//     Serial.println(url);
//     Serial.println(json);

//     http.setTimeout(7000);
//     http.begin(url);
//     http.addHeader("Content-Type", "application/json");
//     http.addHeader("Connection", "close");

//     int code = http.POST(json);

//     Serial.print("HTTP POST code: ");
//     Serial.println(code);

//     if (code > 0)
//     {
//         String response = http.getString();
//         Serial.print("Response: ");
//         Serial.println(response);
//     }
//     else
//     {
//         Serial.print("HTTP POST error: ");
//         Serial.println(http.errorToString(code));
//     }

//     http.end();
// }

// // ================= HTTP GET CONTROL =================
// void getControlFromWeb()
// {
//     if (WiFi.status() != WL_CONNECTED)
//     {
//         return;
//     }

//     HTTPClient http;
//     String url = SERVER + "/api/control";

//     http.setTimeout(5000);
//     http.begin(url);
//     http.addHeader("Connection", "close");

//     int code = http.GET();

//     if (code == 200)
//     {
//         String payload = http.getString();

//         String newMode = currentMode;

//         if (payload.indexOf("\"mode\":\"manual\"") >= 0)
//         {
//             newMode = "manual";
//         }

//         if (payload.indexOf("\"mode\":\"auto\"") >= 0)
//         {
//             newMode = "auto";
//         }

//         bool newFan =
//             payload.indexOf("\"fan\":1") >= 0 ||
//             payload.indexOf("\"fan\":true") >= 0;

//         bool newLight =
//             payload.indexOf("\"light\":1") >= 0 ||
//             payload.indexOf("\"light\":true") >= 0;

//         if (newMode == "manual")
//         {
//             currentMode = "manual";
//             fanState = newFan;
//             lightState = newLight;

//             sendControlToNode3();
//         }

//         if (newMode == "auto")
//         {
//             currentMode = "auto";

//             // Vào auto thì tính rule theo dữ liệu Node 1 gần nhất
//             autoControlFromNode1();
//         }
//     }
//     else if (code < 0)
//     {
//         Serial.print("GET control error: ");
//         Serial.println(http.errorToString(code));
//     }

//     http.end();
// }

// // ================= ESP-NOW RECEIVE =================
// void onDataRecv(const uint8_t *mac, const uint8_t *incomingData, int len)
// {
//     SensorData tempData;
//     memcpy(&tempData, incomingData, sizeof(tempData));

//     Serial.println();
//     Serial.println("===== GATEWAY RECEIVE ESP-NOW =====");
//     Serial.print("Node ID: ");
//     Serial.println(tempData.node_id);
//     Serial.print("Temp: ");
//     Serial.println(tempData.temp);
//     Serial.print("Hum: ");
//     Serial.println(tempData.hum);
//     Serial.print("Soil: ");
//     Serial.println(tempData.soil_percent);
//     Serial.print("Rain: ");
//     Serial.println(tempData.rain_percent);
//     Serial.print("Lux: ");
//     Serial.println(tempData.lux);
//     Serial.print("Serial: ");
//     Serial.println(tempData.serial);

//     if (tempData.node_id == 1)
//     {
//         node1Data = tempData;
//         displayLCD1();
//         autoControlFromNode1();
//     }

//     if (tempData.node_id == 2)
//     {
//         node2Data = tempData;
//         displayLCD2();
//     }

//     pendingData = tempData;
//     hasPendingData = true;
// }

// // ================= SETUP =================
// void setup()
// {
//     Serial.begin(115200);
//     delay(1000);

//     Wire.begin(21, 22);

//     lcd1.init();
//     lcd1.backlight();
//     lcd1.clear();
//     lcd1.setCursor(0, 0);
//     lcd1.print("LCD 0x26 OK");

//     lcd2.init();
//     lcd2.backlight();
//     lcd2.clear();
//     lcd2.setCursor(0, 0);
//     lcd2.print("LCD 0x27 OK");

//     connectWiFi();

//     configTime(7 * 3600, 0, "pool.ntp.org", "time.nist.gov");

//     testServerConnection();

//     if (esp_now_init() != ESP_OK)
//     {
//         Serial.println("ESP-NOW init failed");
//         return;
//     }

//     esp_now_register_recv_cb(onDataRecv);

//     esp_now_peer_info_t peerInfo = {};
//     memcpy(peerInfo.peer_addr, node3Mac, 6);
//     peerInfo.channel = WiFi.channel();
//     peerInfo.encrypt = false;

//     if (esp_now_add_peer(&peerInfo) != ESP_OK)
//     {
//         Serial.println("Add Node 3 peer failed");
//     }
//     else
//     {
//         Serial.println("Add Node 3 peer OK");
//     }

//     Serial.println("Gateway ready");
// }

// // ================= LOOP =================
// void loop()
// {
//     static unsigned long lastControlCheck = 0;
//     static unsigned long lastWiFiCheck = 0;

//     if (millis() - lastWiFiCheck >= 5000)
//     {
//         lastWiFiCheck = millis();
//         checkWiFiReconnect();
//     }

//     if (hasPendingData)
//     {
//         SensorData dataToPost = pendingData;
//         hasPendingData = false;

//         postSensorToWeb(dataToPost);
//     }

//     if (millis() - lastControlCheck >= 2000)
//     {
//         lastControlCheck = millis();
//         getControlFromWeb();
//     }
// }