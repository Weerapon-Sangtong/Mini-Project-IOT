#include <ArduinoJson.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <HTTPClient.h>
#include <Arduino.h>
#include <ESP32Servo.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include "DHT.h"
// #include <WiFiClientSecure.h> 
#include <WiFiClient.h> 

#define SW_RETSET_WiFi 35
#define DHTPIN 13
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

LiquidCrystal_I2C lcd(0x3F, 16, 2);
unsigned long previousMillisLCD = 0;
const long intervalLCD = 1000;  // อัปเดตจอทุก 1 วินาที

#define irPinIn 27    // IR sensor สำหรับตรวจจับรถขาเข้า
#define ledRed 16    // LED สีแดง
#define ledGreen 19  // LED สีเขียว

#define led 17
#define servoPin 18
#define servoPin2 4
Servo servoIn;
Servo servoIn2;
unsigned long previousMillis = 0;
const long interval = 500;  // ตั้งค่าช่วงเวลาในการตรวจจับ
int start = 0;
#define coinSensorPin 12  // ขาที่เชื่อมต่อกับเซ็นเซอร์ตรวจจับเหรียญ

float d_temperature = 0.0;
float d_humidity = 0.0;

volatile int coinCount = 0;  // ตัวแปรเก็บจำนวนเหรียญที่ผ่าน
volatile int lastCoinCount = 0;

unsigned long previousMillisDHT = 0;
unsigned long previousMillisWiFiReset = 0;
const long intervalDHT = 10000;
const long intervalWiFiReset = 5000;
bool resetInitiated = false;

#define piezoPin 33   // ขา Analog สำหรับอ่านค่าจาก Piezo
#define buzzer 14      // ขา buzzer แสดงการสั่นสะเทือน
unsigned long buzzerStartMillis = 0;
int buzzerStep = 0;
bool buzzerActive = false;
const int threshold = 500; // ค่าที่กำหนดให้ถือว่ามีการสั่น
const int duration = 5000; // เวลาที่ต้องการตรวจจับการสั่นสะเทือน (5 วินาที)
const int buzzerOnTime = 500; // เวลาที่ต้องเปิด LED (5 วินาที)

unsigned long startTime = 0;
unsigned long buzzerStartTime = 0;
bool isVibrating = false;
bool buzzerState = false;

String serverName1 = "http://192.168.103.197:81/miniProject/API/dht_insert.php"; 
String serverName2 = "http://192.168.103.197:81/miniProject/API/count_coin.php"; 
String serverName3 = "http://192.168.103.197:81/miniProject/API/get_servo.php?s_name=servo";
String serverName4 = "http://192.168.103.197:81/miniProject/API/get_led.php?l_name=led";
String serverName5 = "http://192.168.103.197:81/miniProject/API/get_vibration.php";
// WiFiClientSecure client;
WiFiClient client;
WiFiManager wm;  // WiFiManager global object
// AsyncWebServer server(8080);  // Web Server บนพอร์ต 8080

void countCoin() {
  coinCount++;  // เพิ่มค่าทุกครั้งที่เหรียญผ่าน
}

void setup() {
  Serial.begin(115200);
  dht.begin();  
  pinMode(led,OUTPUT);
  pinMode(buzzer, OUTPUT);
  pinMode(SW_RETSET_WiFi, INPUT_PULLUP);
  pinMode(coinSensorPin, INPUT_PULLUP);  // ตั้งเป็น INPUT_PULLUP เพื่อลดสัญญาณรบกวน
  attachInterrupt(digitalPinToInterrupt(coinSensorPin), countCoin, FALLING); // ตรวจจับขอบขาลง (HIGH -> LOW)
  servoIn.attach(servoPin);  // กำหนดพิน Servo
  servoIn.write(start);      // ตั้งที่กั้นให้ปิดในตอนเริ่มต้น
  servoIn.attach(servoPin, 500, 2400);
  pinMode(irPinIn, INPUT);   // กำหนดพิน IR ขาเข้า
  servoIn2.attach(servoPin2);
  servoIn2.attach(servoPin2, 500, 2400);
  pinMode(ledRed, OUTPUT);   // กำหนดพิน LED สีแดงเป็น Output
  pinMode(ledGreen, OUTPUT); // กำหนดพิน LED สีเขียวเป็น Output
  setupWiFi();
  lcd.begin();
  lcd.backlight();

  // แสดงข้อความเริ่มต้น
  lcd.setCursor(0, 0);
  lcd.print("Coin Counting");
  lcd.setCursor(0, 1);
  lcd.print("Machine!!!!");
    
  delay(3000); // แสดงข้อความเริ่มต้น 3 วินาที
  lcd.clear();
}

void loop() {
  unsigned long currentMillis = millis();

  checkWiFiReset(currentMillis);
  readDHT(currentMillis);
  displayCoinCount();
  servoManage();
  ledManage();
  Vibration_Sensor();
  servoAuto();
  Vibration_Sensor();
  beepBuzzer();
  displayDHTOnLCD();
}

void setupWiFi() {
  Serial.println("Starting WiFi Manager...");
  if (WiFi.SSID() != "") {
    Serial.println("WiFi already configured, trying to connect...");
    WiFi.begin();
    
    unsigned long startAttemptTime = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 5000) {
      yield();  // อนุญาตให้ระบบทำงานอย่างอื่นระหว่างรอ
    }
  }

  bool res = wm.autoConnect("Coin Counting Machine", "password");

  if (!res) {
    Serial.println("Failed to connect");
  } else {
    Serial.println("Connected... Success!");
  }
}

void checkWiFiReset(unsigned long currentMillis) {
  if (digitalRead(SW_RETSET_WiFi) == LOW) {
    if (!resetInitiated) {
      Serial.println("WiFi Reset? Please wait 5s.");
      resetInitiated = true;
      previousMillisWiFiReset = currentMillis;
    } else if (currentMillis - previousMillisWiFiReset >= intervalWiFiReset) {
      if (digitalRead(SW_RETSET_WiFi) == LOW) {
        Serial.println("Resetting WiFi settings...");
        wm.resetSettings();
        ESP.restart();
      }
      resetInitiated = false;
    }
  } else {
    resetInitiated = false;
}
}

void readDHT(unsigned long currentMillis) {
  if (currentMillis - previousMillisDHT >= intervalDHT) {
    previousMillisDHT = currentMillis;

    d_temperature = dht.readTemperature();
    d_humidity = dht.readHumidity();

    Serial.print("Temp: ");
    Serial.println(d_temperature);
    Serial.print("Humidity: ");
    Serial.println(d_humidity);

    sendDataToServer();
  }
}

// ฟังก์ชันส่งข้อมูลไปยังเซิร์ฟเวอร์
void sendDataToServer() {
  if (WiFi.status() == WL_CONNECTED) {
    // HTTPClient https;
    HTTPClient http;
    // client.setInsecure();
    // https.begin(client, serverName1);
    http.begin(client, serverName1);

    // https.addHeader("Content-Type", "application/json");
    http.addHeader("Content-Type", "application/json");
    StaticJsonDocument<200> jsonDoc;
    jsonDoc["d_temperature"] = d_temperature;
    jsonDoc["d_humidity"] = d_humidity;
    jsonDoc["s_name"] = "dht11";

    String jsonString;
    serializeJson(jsonDoc, jsonString);
    // int httpResponseCode = https.PATCH(jsonString);
    int httpResponseCode = http.PATCH(jsonString);

    if (httpResponseCode > 0) {
      // String response = https.getString();
      String response = http.getString();
      Serial.print("HTTP Response code: ");
      Serial.println(httpResponseCode);
      Serial.print("Server response: ");
      Serial.println(response);
    } else {
      Serial.print("Error code: ");
      Serial.println(httpResponseCode);
    }

    // https.end();
    http.end();
  } else {
    Serial.println("WiFi Disconnected");
  }
}

void displayCoinCount() {
  if (coinCount != lastCoinCount) {
    Serial.print("จำนวนเหรียญที่ผ่าน: ");
    Serial.println(coinCount);
    lastCoinCount = coinCount;
    sendCoin();
    if(lastCoinCount >= 100){
      lastCoinCount = 0;
      coinCount = 0;
    }
  }
}

void sendCoin() {
  if (WiFi.status() == WL_CONNECTED) {
    // HTTPClient https;
    HTTPClient http;
    // client.setInsecure();
    // https.begin(client, serverName2);
    http.begin(client, serverName2);

    // https.addHeader("Content-Type", "application/json");
    http.addHeader("Content-Type", "application/json");
    StaticJsonDocument<200> jsonDoc;
    jsonDoc["s_status"] = 1;
    jsonDoc["s_name"] = "count";

    String jsonString;
    serializeJson(jsonDoc, jsonString);
    // int httpResponseCode2 = https.PATCH(jsonString);
    int httpResponseCode2 = http.PATCH(jsonString);

    if (httpResponseCode2 > 0) {
      // String response = https.getString();
      String response = http.getString();
      Serial.print("HTTP Response code: ");
      Serial.println(httpResponseCode2);
      Serial.print("Server response: ");
      Serial.println(response);
    } else {
      Serial.print("Error code: ");
      Serial.println(httpResponseCode2);
    }

    // https.end();
    http.end();
  } else {
    Serial.println("WiFi Disconnected");
  }
}

void servoManage(){
if (WiFi.status() == WL_CONNECTED) {
            HTTPClient http;
            // https.begin(serverName3);
            http.begin(serverName3);
            int httpResponseCode3 = http.GET();

            if (httpResponseCode3 == 200) {
                String response = http.getString();
               // Serial.println("Server Response: " + response);  // Debug ตรวจสอบข้อมูลที่ได้รับ

                DynamicJsonDocument doc(512);
                DeserializationError error = deserializeJson(doc, response);

               if (!error) {
                int id = doc["s_status"];  // อ่านค่า s_status จาก JSON Object

                // Serial.print("Servo Status ID: ");
                // Serial.println(id);

                if (id == 1) {
                    servoIn.write(90);  // เปิดเซอร์โว
                } else {
                    servoIn.write(0);   // ปิดเซอร์โว
                }
                } else {
                Serial.println("JSON Parsing Failed!");  // หาก JSON ผิดพลาด
                }
              } else {
                Serial.print("Error in HTTP request, code: ");
                Serial.println(httpResponseCode3);
              }   

              http.end();  // ปิดการเชื่อมต่อ
        } else {
            Serial.println("WiFi Disconnected");
        }
}

void ledManage(){
if (WiFi.status() == WL_CONNECTED) {
            HTTPClient http;
            // https.begin(serverName3);
            http.begin(serverName4);
            int httpResponseCode4 = http.GET();

            if (httpResponseCode4 == 200) {
                String response = http.getString();
                Serial.println("Server Response: " + response);  // Debug ตรวจสอบข้อมูลที่ได้รับ

                DynamicJsonDocument doc(512);
                DeserializationError error = deserializeJson(doc, response);

               if (!error) {
                int l_id = doc["l_status"];  // อ่านค่า s_status จาก JSON Object

                Serial.print("Led Status ID: ");
                // Serial.println(l_id);

                if (l_id == 1) {
                    digitalWrite(led,HIGH); // เปิดเซอร์โว
                    Serial.println(l_id);
                } else {
                    digitalWrite(led,LOW);   // ปิดเซอร์โว
                    Serial.println(l_id);
                }
                } else {
                Serial.println("JSON Parsing Failed!");  // หาก JSON ผิดพลาด
                }
              } else {
                Serial.print("Error in HTTP request, code: ");
                Serial.println(httpResponseCode4);
              }   

              http.end();  // ปิดการเชื่อมต่อ
        } else {
            Serial.println("WiFi Disconnected");
        }
}

void Vibration_Sensor() {
    int sensorValue = analogRead(piezoPin);
    Serial.println(sensorValue);

    if (sensorValue > threshold) {
        if (startTime == 0) { 
            startTime = millis(); // เริ่มจับเวลาเมื่อพบการสั่น
        }
        if (millis() - startTime >= duration) {
            isVibrating = true; // ครบ 5 วินาทีของการสั่นต่อเนื่อง
        }

    if (WiFi.status() == WL_CONNECTED) {
    // HTTPClient https;
    HTTPClient http;
    // client.setInsecure();
    // https.begin(client, serverName1);
    http.begin(client, serverName5);

    // https.addHeader("Content-Type", "application/json");
    http.addHeader("Content-Type", "application/json");
    StaticJsonDocument<200> jsonDoc;
    jsonDoc["s_status"] = 1;
    jsonDoc["s_name"] = "vibration";

    String jsonString;
    serializeJson(jsonDoc, jsonString);
    // int httpResponseCode = https.PATCH(jsonString);
    int httpResponseCode = http.PATCH(jsonString);

    if (httpResponseCode > 0) {
      // String response = https.getString();
      String response = http.getString();
      Serial.print("HTTP Response code: ");
      Serial.println(httpResponseCode);
      Serial.print("Server response: ");
      Serial.println(response);
    } else {
      Serial.print("Error code: ");
      Serial.println(httpResponseCode);
    }

    // https.end();
    http.end();
  } else {
    Serial.println("WiFi Disconnected");
  }

    } else {
        startTime = 0; // รีเซ็ตถ้าไม่มีการสั่นสะเทือนต่อเนื่อง
        isVibrating = false;

        if (WiFi.status() == WL_CONNECTED) {
    // HTTPClient https;
    HTTPClient http;
    // client.setInsecure();
    // https.begin(client, serverName1);
    http.begin(client, serverName5);

    // https.addHeader("Content-Type", "application/json");
    http.addHeader("Content-Type", "application/json");
    StaticJsonDocument<200> jsonDoc;
    jsonDoc["s_status"] = 0;
    jsonDoc["s_name"] = "vibration";

    String jsonString;
    serializeJson(jsonDoc, jsonString);
    // int httpResponseCode = https.PATCH(jsonString);
    int httpResponseCode = http.PATCH(jsonString);

    if (httpResponseCode > 0) {
      // String response = https.getString();
      String response = http.getString();
      Serial.print("HTTP Response code: ");
      Serial.println(httpResponseCode);
      Serial.print("Server response: ");
      Serial.println(response);
    } else {
      Serial.print("Error code: ");
      Serial.println(httpResponseCode);
    }

    // https.end();
    http.end();
  } else {
    Serial.println("WiFi Disconnected");
  }

    }

    if (isVibrating) {
        startBuzzerBeep();  // เรียกให้ buzzer ทำงาน
    }
}


void servoAuto() {
  unsigned long currentMillis = millis();
  int irIn = digitalRead(irPinIn);
  
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    Open1(irIn);
    Serial.println(irIn);
  }
}

void Open1(int In) {
  if (In == 0) {  // ถ้ารถอยู่ในระยะตรวจจับของ IR Sensor ขาเข้า
    servoIn.write(0);  // เปิดที่กั้น 90 องศา
    digitalWrite(ledRed, LOW);
    digitalWrite(ledGreen, HIGH);
  } else {
    servoIn.write(60);  // ปิดที่กั้น 180 องศา
    digitalWrite(ledRed, HIGH);
    digitalWrite(ledGreen, LOW);
  }
  Serial.println("Open1");
}

void beepBuzzer() {
    unsigned long currentMillis = millis();

    if (buzzerActive) {
        if (buzzerStep % 2 == 0) {  // เปิดเสียง
            if (currentMillis - buzzerStartMillis >= 200) {
                ledcWriteTone(0, 0);  // ปิดเสียง
                buzzerStartMillis = currentMillis;
                buzzerStep++;
            }
        } else {  // ปิดเสียง
            if (currentMillis - buzzerStartMillis >= 200) {
                if (buzzerStep < 5) {  // ทำซ้ำ 3 ครั้ง
                    ledcWriteTone(0, 1000);  // เปิดเสียง 1kHz
                    buzzerStartMillis = currentMillis;
                    buzzerStep++;
                } else {
                    buzzerActive = false;  // จบการทำงาน
                }
            }
        }
    }
}

void startBuzzerBeep() {
    if (!buzzerActive) {
        buzzerActive = true;
        buzzerStep = 0;
        buzzerStartMillis = millis();
        ledcWriteTone(0, 1000);  // เริ่มเสียงแรก
    }
}

void displayDHTOnLCD() {
   unsigned long currentMillis = millis();
   if (currentMillis - previousMillisLCD >= intervalLCD) {
    previousMillisLCD = currentMillis;
    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("Temp: ");
    lcd.print(d_temperature, 1);
    lcd.print(" C");

    lcd.setCursor(0, 1);
    lcd.print("Humidity: ");
    lcd.print(d_humidity, 1);
    lcd.print("%");
   }
}
