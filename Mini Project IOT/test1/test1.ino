#include <WiFi.h>
#include <HTTPClient.h>
#include <DHT.h>
#include <ESP32Servo.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

// กำหนดขาเชื่อมต่อ
#define DHTPIN 15      // GPIO ที่เชื่อมต่อ DHT22
#define DHTTYPE DHT22 
DHT dht(DHTPIN, DHTTYPE);

const int pingPin = 19; //D19
int inPin = 18; //D18

int led = 26;

int buttonThief = 32;
int buttonCount = 35;
int buttonReset = 34;
int buttonOpen = 33;
int buzzer = 14;
int count = 0;

unsigned long buttonPressTime = 0;
bool buttonPressed = false;

const int servoPin1 = 13;
const int servoPin2 = 12;
Servo servo1;
Servo servo2;

const char* ssid = "Wokwi-GUEST";  // ชื่อ WiFi (Wokwi ฟรี)
const char* password = "";  // Wokwi ไม่ต้องใส่รหัสผ่าน

void connectWiFi() {
    WiFi.begin(ssid, password);
    Serial.print("Connecting to WiFi ..");
    while (WiFi.status() != WL_CONNECTED) {
        delay(1000);
        Serial.print(".");
    }
    Serial.println("\nWiFi connected!");
}

void task1(void *pvParam) {
    while (1) {
      float h = dht.readHumidity();
      float t = dht.readTemperature();
      Serial.println("Task 1 running");
      // แสดงค่าอุณหภูมิและความชื้น
      Serial.print("Temperature: ");
      Serial.print(t);
      Serial.println(" C");
      Serial.print("THumidity: ");
      Serial.print(h);
      Serial.println(" %");
      vTaskDelay(1000 / portTICK_PERIOD_MS); // รอ 1 วินาที
    }
}

void task2(void *pvParam){
long duration, cm;
pinMode(pingPin, OUTPUT);
digitalWrite(pingPin, LOW);
delayMicroseconds(2);
digitalWrite(pingPin, HIGH);
delayMicroseconds(5);
digitalWrite(pingPin, LOW);
pinMode(inPin, INPUT);
duration = pulseIn(inPin, HIGH);
cm = microsecondsToCentimeters(duration);
Serial.println("Task 2 running");
Serial.print("range: ");
Serial.print(cm);
Serial.print(" cm");
Serial.println();
if(cm < 10){
  servo1.write(0);
}else{
  servo1.write(90);
}
}
long microsecondsToCentimeters(long microseconds)
{
return microseconds / 29 / 2;
}

void task3(void *pvParam){
if (digitalRead(buttonThief) == HIGH) { // ตรวจสอบว่าปุ่มถูกกด
    vTaskDelay(5000 / portTICK_PERIOD_MS);
    if (digitalRead(buttonThief) == LOW) {
      buttonPressed = true;
    }
  }else{
    buttonPressed = false;
  }
  if (digitalRead(buttonCount) == HIGH){
  count ++;
  }
  if (digitalRead(buttonReset) == HIGH){
  count = 0;
  digitalWrite(buzzer, LOW);
  }
  if (digitalRead(buttonOpen) == HIGH){
    servo2.write(0);
    digitalWrite(led, HIGH);
  }else {
    servo2.write(90);
    digitalWrite(led, LOW);
  }
Serial.println("Task 3 running");
Serial.print("amount of money: ");
Serial.print(count);
Serial.print(" coin");
Serial.println();
}

void setup() {
  Serial.begin(115200);
  pinMode(buttonThief, INPUT);
  pinMode(buttonCount, INPUT);
  pinMode(buttonReset, INPUT);
  pinMode(buttonOpen, INPUT);
  pinMode(buzzer, OUTPUT);
  digitalWrite(buzzer, LOW);
  pinMode(led, OUTPUT);
  digitalWrite(led, LOW);
  dht.begin();
  servo1.attach(servoPin1, 500, 2400);
  servo2.attach(servoPin2, 500, 2400);
  // เชื่อมต่อ Wi-Fi
  connectWiFi();
   // สร้าง Task
  BaseType_t task1_status = xTaskCreate(task1, "DHT Task", 4096, NULL, 1, NULL);
  BaseType_t task2_status = xTaskCreate(task1, "Ultrasonic Task", 4096, NULL, 1, NULL);
  BaseType_t task3_status = xTaskCreate(task1, "Button Task", 4096, NULL, 1, NULL);
      // ตรวจสอบว่าการสร้าง Task สำเร็จหรือไม่
  configASSERT(task1_status == pdPASS);
  configASSERT(task2_status == pdPASS);
  configASSERT(task3_status == pdPASS);
}

void loop() {
}

