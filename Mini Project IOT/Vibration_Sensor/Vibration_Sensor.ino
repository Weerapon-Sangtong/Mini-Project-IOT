const int piezoPin = 36;   // ขา Analog สำหรับอ่านค่าจาก Piezo
const int buzzer = 14;      // ขา buzzer แสดงการสั่นสะเทือน
const int threshold = 100; // ค่าที่กำหนดให้ถือว่ามีการสั่น
const int duration = 5000; // เวลาที่ต้องการตรวจจับการสั่นสะเทือน (5 วินาที)
const int buzzerOnTime = 5000; // เวลาที่ต้องเปิด LED (5 วินาที)

unsigned long startTime = 0;
unsigned long buzzerStartTime = 0;
bool isVibrating = false;
bool buzzerState = false;

void setup() {
    Serial.begin(115200);
    pinMode(buzzer, OUTPUT);
}

void loop() {
    int sensorValue = analogRead(piezoPin);
    Serial.println(sensorValue);

    if (sensorValue > threshold) {
        if (startTime == 0) { 
            startTime = millis(); // เริ่มจับเวลาเมื่อพบการสั่น
        }
        if (millis() - startTime >= duration) {
            isVibrating = true; // ครบ 5 วินาทีของการสั่นต่อเนื่อง
        }
    } else {
        startTime = 0; // รีเซ็ตถ้าไม่มีการสั่นสะเทือนต่อเนื่อง
        isVibrating = false;
    }

    if (isVibrating && !buzzerState) {
        digitalWrite(buzzer, HIGH);
        buzzerStartTime = millis();
        buzzerState = true;
    }

    if (buzzerState && millis() - buzzerStartTime >= buzzerOnTime) {
        digitalWrite(buzzer, LOW);
        buzzerState = false;
    }
}
