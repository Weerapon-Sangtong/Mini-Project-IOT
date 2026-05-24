#define coinSensorPin 2  // ขาที่เชื่อมต่อกับเซ็นเซอร์ตรวจจับเหรียญ

volatile int coinCount = 0;  // ตัวแปรเก็บจำนวนเหรียญที่ผ่าน

// ฟังก์ชันสำหรับนับเหรียญเมื่อมีเหรียญผ่านเซ็นเซอร์
void countCoin() {
  coinCount++;  // เพิ่มค่าทุกครั้งที่เหรียญผ่าน
}

void setup() {
  Serial.begin(9600);
  pinMode(coinSensorPin, INPUT_PULLUP);  // ตั้งเป็น INPUT_PULLUP เพื่อลดสัญญาณรบกวน
  attachInterrupt(digitalPinToInterrupt(coinSensorPin), countCoin, FALLING); // ตรวจจับขอบขาลง (HIGH -> LOW)
}

void loop() {
  // แสดงค่าจำนวนเหรียญที่ผ่านทุก 1 วินาที
  Serial.print("จำนวนเหรียญที่ผ่าน: ");
  Serial.println(coinCount);

  delay(1000);  // หน่วงเวลา 1 วินาทีเพื่อให้ Serial Monitor อ่านค่าได้ง่ายขึ้น
}