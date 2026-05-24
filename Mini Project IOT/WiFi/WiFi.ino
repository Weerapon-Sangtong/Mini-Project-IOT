#include <WiFi.h>
#include <WiFiManager.h>

#define SW_RESET_WIFI 35  // กำหนดขาพินของปุ่มรีเซ็ต

WiFiManager wm;  // WiFiManager global object
bool resetTriggered = false;  // ป้องกันการรีเซ็ตซ้ำ
unsigned long buttonPressTime = 0;  // เวลาที่เริ่มกดปุ่ม
bool isButtonPressed = false;  // ตรวจสอบสถานะปุ่ม

void setup() {
  Serial.begin(115200);
  pinMode(SW_RESET_WIFI, INPUT_PULLUP);  // ใช้ Pull-up เพื่อลด noise

  Serial.println("Starting WiFi Manager...");
  bool res = wm.autoConnect("Coin Counting Machine", "password");

  if (!res) {
    Serial.println("Failed to connect");
  } else {
    Serial.println("Connected... Success!");
  }
}

void loop() {
  checkResetButton();
}

void checkResetButton() {
  if (digitalRead(SW_RESET_WIFI) == LOW) {  
    if (!isButtonPressed) {  
      isButtonPressed = true;  
      buttonPressTime = millis();  // บันทึกเวลาที่กดปุ่ม
    }
    
    // ถ้ากดค้างไว้เกิน 5 วินาที
    if (millis() - buttonPressTime >= 5000 && !resetTriggered) {
      Serial.println("Resetting WiFi settings...");
      resetTriggered = true;  
      wm.resetSettings();  
      delay(1000);  // หน่วงเวลาก่อนรีสตาร์ท
      Serial.println("Restarting ESP...");
      ESP.restart();
    }
  } else {  
    // ถ้าปล่อยปุ่ม รีเซ็ตตัวแปร
    isButtonPressed = false;
    buttonPressTime = 0;
  }
}
