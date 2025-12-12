# คู่มือการติดตั้งฮาร์ดแวร์
## IoT Fire Detection System Hardware Installation Guide

---

## 📋 สารบัญ

1. [เตรียมอุปกรณ์](#1-เตรียมอุปกรณ์)
2. [การเชื่อมต่อวงจร](#2-การเชื่อมต่อวงจร)
3. [การทดสอบฮาร์ดแวร์](#3-การทดสอบฮาร์ดแวร์)
4. [การติดตั้งในกล่องกันน้ำ](#4-การติดตั้งในกล่องกันน้ำ)
5. [การติดตั้งภาคสนาม](#5-การติดตั้งภาคสนาม)
6. [Troubleshooting](#6-troubleshooting)

---

## 1. เตรียมอุปกรณ์

### 1.1 ตรวจสอบอุปกรณ์ที่จำเป็น

ก่อนเริ่มติดตั้ง ให้ตรวจสอบว่ามีอุปกรณ์ครบตามรายการ:

#### อุปกรณ์หลัก:
- [ ] ESP32 Development Board (1 ชิ้น)
- [ ] MicroSD Card Module (1 ชิ้น)
- [ ] MicroSD Card 8-16GB Class 10 (1 ชิ้น)
- [ ] USB Cable (Micro USB หรือ USB-C)
- [ ] สาย Jumper Wires Female-Female (10 เส้น)
- [ ] แหล่งจ่ายไฟ 5V/2A
- [ ] Breadboard (สำหรับทดสอบ)

#### เครื่องมือ:
- [ ] คอมพิวเตอร์พร้อม Arduino IDE
- [ ] Multimeter (แนะนำ)
- [ ] ไขควงขนาดเล็ก
- [ ] กาวยางแท่ง / เทปกาว

---

## 2. การเชื่อมต่อวงจร

### 2.1 การเชื่อมต่อ SD Card Module

#### ขั้นตอนที่ 1: ศึกษา Pin Layout

**ESP32 DevKit Pin Layout:**
```
                    ESP32 DevKit
     ┌──────────────────────────────────┐
     │                                  │
3.3V │ 3V3  ┌────────────────┐     GND │ GND
     │ EN   │   ESP32-WROOM  │     G23 │ GPIO23 (MOSI)
     │ VP   │                │     G22 │ GPIO22
     │ VN   │     ANTENNA    │     TX  │
     │ G34  │                │     RX  │
     │ G35  └────────────────┘     G21 │ GPIO21
     │ G32                        G19  │ GPIO19 (MISO)
     │ G33                        G18  │ GPIO18 (SCK)
     │ G25                        G5   │ GPIO5 (CS)
     │ G26                        TX2  │
     │ G27                        RX2  │
     │ G14                        G4   │ GPIO4
     │ G12                        G2   │ GPIO2 (LED)
5V   │ VIN                        G15  │
     └──────────────────────────────────┘
```

**SD Card Module:**
```
┌──────────────┐
│ SD Card Slot │
└──────┬───────┘
       │
┌──────┴───────┐
│   CS   VCC   │
│   SCK  MISO  │
│   MOSI GND   │
└──────────────┘
```

#### ขั้นตอนที่ 2: เชื่อมต่อสาย

**ตารางการเชื่อมต่อ:**

| ESP32 Pin | SD Card Module Pin | สีสายแนะนำ | หน้าที่ |
|-----------|-------------------|-----------|--------|
| GPIO 23 | MOSI | น้ำเงิน | Data Output |
| GPIO 19 | MISO | เขียว | Data Input |
| GPIO 18 | SCK | เหลือง | Clock |
| GPIO 5 | CS | ส้ม | Chip Select |
| 3.3V | VCC | แดง | Power |
| GND | GND | ดำ | Ground |

#### ขั้นตอนที่ 3: การต่อสายบน Breadboard

```
Breadboard Layout:
──────────────────────────────────────────────────

Power Rails:
[+] Red    ──┬──> 3.3V from ESP32
[–] Black  ──┴──> GND from ESP32

ESP32 Side:                  SD Module Side:
─────────────                ───────────────
GPIO23 ──────────────────────> MOSI
GPIO19 ──────────────────────> MISO
GPIO18 ──────────────────────> SCK
GPIO5  ──────────────────────> CS
3.3V   ──────────────────────> VCC
GND    ──────────────────────> GND
```

**ภาพประกอบการต่อสาย:**
```
     ESP32                     SD Card Module
  ┌──────────┐                 ┌────────────┐
  │          │                 │            │
  │  GPIO23  ├─────[Blue]──────┤ MOSI       │
  │  GPIO19  ├─────[Green]─────┤ MISO       │
  │  GPIO18  ├─────[Yellow]────┤ SCK        │
  │  GPIO5   ├─────[Orange]────┤ CS         │
  │  3.3V    ├─────[Red]───────┤ VCC        │
  │  GND     ├─────[Black]─────┤ GND        │
  │          │                 │            │
  └──────────┘                 └────────────┘
```

#### ⚠️ ข้อควรระวัง:
1. **ต้องใช้ 3.3V** ไม่ใช่ 5V (อาจทำให้ ESP32 เสียหายได้)
2. **ความยาวสาย** ไม่ควรเกิน 20-30 cm
3. **ต่อ GND ให้ดี** ป้องกันสัญญาณรบกวน
4. **ไม่ถอดเสียบ SD Card** ขณะที่ระบบทำงาน

---

### 2.2 การเชื่อมต่อ Status LED (Optional)

#### วงจร LED พื้นฐาน:

```
GPIO2 ───┬───[220Ω Resistor]───┬──> LED Anode (+)
         │                     │
         │                     └──> LED Cathode (-) ──> GND
         │
    (สามารถใช้ LED
     หลายสีได้)
```

**การคำนวณความต้านทาน:**
```
สูตร: R = (Vcc - Vf) / I

Vcc = 3.3V (ESP32 GPIO Voltage)
Vf  = 2.0V (LED Forward Voltage, typical)
I   = 10mA = 0.01A (กระแสผ่าน LED)

R = (3.3 - 2.0) / 0.01 = 130Ω

แนะนำใช้ 220Ω (ค่ามาตรฐาน) เพื่อความปลอดภัย
```

#### การต่อ LED หลายสี:

```
GPIO2 ──[220Ω]──┬──> LED Red (+) ──> GND
                │
GPIO4 ──[220Ω]──┼──> LED Green (+) ──> GND
                │
GPIO15──[220Ω]──┴──> LED Blue (+) ──> GND

สถานะที่แสดง:
- Red: Error/Fire Alert
- Green: Normal Operation
- Blue: WiFi Connecting
```

---

### 2.3 การเชื่อมต่อ Buzzer (Optional)

```
GPIO4 ───┬──> Buzzer (+)
         │
         └──> Buzzer (-) ──> GND

หมายเหตุ: ใช้ Active Buzzer (ไม่ต้องใช้ PWM)
```

---

### 2.4 การเชื่อมต่อ RTC Module (Optional)

**DS3231 RTC Module:**

| ESP32 Pin | RTC Module Pin | หน้าที่ |
|-----------|---------------|--------|
| GPIO 21 | SDA | I2C Data |
| GPIO 22 | SCL | I2C Clock |
| 3.3V | VCC | Power |
| GND | GND | Ground |

```
     ESP32                    DS3231 RTC
  ┌──────────┐               ┌────────────┐
  │          │               │            │
  │  GPIO21  ├───────────────┤ SDA        │
  │  GPIO22  ├───────────────┤ SCL        │
  │  3.3V    ├───────────────┤ VCC        │
  │  GND     ├───────────────┤ GND        │
  │          │               │            │
  └──────────┘               └────────────┘
```

---

### 2.5 วงจรรวมฉบับสมบูรณ์

```
┌─────────────────────────────────────────────────────────────────┐
│                        Complete Wiring                          │
└─────────────────────────────────────────────────────────────────┘

                        ESP32 DevKit
                     ┌────────────────┐
                     │                │
           ┌─────────┤ GPIO23         │
           │         │ GPIO19         ├─────────┐
           │     ┌───┤ GPIO18         │         │
           │     │   │ GPIO5          ├───┐     │
           │     │   │                │   │     │
    ┌──────┼─────┼───┤ 3.3V           │   │     │
    │      │     │   │ GND            ├─┐ │     │
    │      │     │   │                │ │ │     │
    │      │     │   │ GPIO2          ├─┼─┼─────┼───> [LED]
    │      │     │   │ GPIO4          ├─┼─┼─────┼───> [Buzzer]
    │      │     │   │ GPIO21         ├─┼─┼─┐   │
    │      │     │   │ GPIO22         ├─┼─┼─┼───┼───┐
    │      │     │   │                │ │ │ │   │   │
    │      │     │   └────────────────┘ │ │ │   │   │
    │      │     │                      │ │ │   │   │
    │      │     │   SD Card Module     │ │ │   │   │
    │      │     │   ┌──────────────┐   │ │ │   │   │
    │      └─────┼───┤ MOSI         │   │ │ │   │   │
    │            └───┤ MISO         │   │ │ │   │   │
    │                │ SCK          │   │ │ │   │   │
    │            ┌───┤ CS           │   │ │ │   │   │
    └────────────┼───┤ VCC          │   │ │ │   │   │
                 └───┤ GND          │   │ │ │   │   │
                     └──────────────┘   │ │ │   │   │
                                        │ │ │   │   │
                     RTC Module         │ │ │   │   │
                     ┌──────────────┐   │ │ │   │   │
                     │ SDA          ├───┘ │ │   │   │
                     │ SCL          ├─────┘ │   │   │
                     │ VCC          ├───────┘   │   │
                     │ GND          ├───────────┘   │
                     └──────────────┘               │
                                                    │
            Common Ground ◄─────────────────────────┘
```

---

## 3. การทดสอบฮาร์ดแวร์

### 3.1 การทดสอบเบื้องต้น

#### ขั้นตอนที่ 1: ตรวจสอบแรงดันไฟ

```bash
# ใช้ Multimeter วัดแรงดัน:
1. ตั้ง Multimeter เป็นโหมด DC Voltage
2. วัดระหว่าง 3.3V กับ GND
   ✓ ควรได้ 3.2-3.4V
3. วัดระหว่าง VIN (5V) กับ GND
   ✓ ควรได้ 4.8-5.2V
```

#### ขั้นตอนที่ 2: ทดสอบการสื่อสาร Serial

```cpp
// Upload โค้ดทดสอบพื้นฐาน:
void setup() {
  Serial.begin(115200);
  Serial.println("ESP32 Test OK!");
}

void loop() {
  Serial.println("Running...");
  delay(1000);
}
```

**ผลลัพธ์ที่ควรเห็น:**
```
ESP32 Test OK!
Running...
Running...
Running...
```

---

### 3.2 การทดสอบ SD Card

```cpp
#include <SD.h>
#include <SPI.h>

#define SD_CS 5

void setup() {
  Serial.begin(115200);
  Serial.println("Testing SD Card...");

  if (!SD.begin(SD_CS)) {
    Serial.println("❌ SD Card initialization failed!");
    return;
  }

  uint8_t cardType = SD.cardType();

  if (cardType == CARD_NONE) {
    Serial.println("❌ No SD Card detected!");
    return;
  }

  Serial.println("✅ SD Card detected!");

  // Print card info
  Serial.print("Card Type: ");
  if (cardType == CARD_MMC) Serial.println("MMC");
  else if (cardType == CARD_SD) Serial.println("SD");
  else if (cardType == CARD_SDHC) Serial.println("SDHC");

  uint64_t cardSize = SD.cardSize() / (1024 * 1024);
  Serial.printf("Card Size: %lluMB\n", cardSize);

  // Test write
  File file = SD.open("/test.txt", FILE_WRITE);
  if (file) {
    file.println("Test Write OK!");
    file.close();
    Serial.println("✅ Write test passed!");
  } else {
    Serial.println("❌ Write test failed!");
  }

  // Test read
  file = SD.open("/test.txt", FILE_READ);
  if (file) {
    Serial.print("File content: ");
    while (file.available()) {
      Serial.write(file.read());
    }
    file.close();
    Serial.println("✅ Read test passed!");
  } else {
    Serial.println("❌ Read test failed!");
  }
}

void loop() {}
```

**ผลลัพธ์ที่ควรเห็น:**
```
Testing SD Card...
✅ SD Card detected!
Card Type: SDHC
Card Size: 15360MB
✅ Write test passed!
File content: Test Write OK!
✅ Read test passed!
```

---

### 3.3 การทดสอบ WiFi

```cpp
#include <WiFi.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

void setup() {
  Serial.begin(115200);
  Serial.println("Testing WiFi...");

  WiFi.begin(ssid, password);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ WiFi Connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
    Serial.print("Signal Strength: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
  } else {
    Serial.println("\n❌ WiFi Connection Failed!");
  }
}

void loop() {}
```

---

### 3.4 Checklist การทดสอบ

| ขั้นตอน | สถานะ | หมายเหตุ |
|---------|-------|----------|
| แรงดัน 3.3V ปกติ | ☐ | 3.2-3.4V |
| Serial Communication | ☐ | Baud 115200 |
| SD Card ตรวจพบ | ☐ | SDHC Type |
| SD Card อ่าน/เขียนได้ | ☐ | Test file OK |
| WiFi เชื่อมต่อได้ | ☐ | ได้ IP Address |
| LED ติดดับได้ | ☐ | ถ้ามี |
| Buzzer ส่งเสียงได้ | ☐ | ถ้ามี |

---

## 4. การติดตั้งในกล่องกันน้ำ

### 4.1 การเตรียมกล่อง

#### อุปกรณ์ที่ต้องการ:
- กล่องกันน้ำ IP65 ขนาด 150x100x70mm
- ซิลิโคนกาว (Silicone Sealant)
- Cable Gland / ยางรองสาย
- Standoff / Spacer สำหรับยึด PCB
- ฟองน้ำกันกระแทก (Optional)

#### ขั้นตอน:

1. **เจาะรูสำหรับสาย USB:**
   ```
   ┌────────────────────┐
   │                    │
   │   [○]              │  <- รูสำหรับ USB Cable
   │                    │
   │  ┌──────────────┐  │
   │  │   ESP32      │  │
   │  │              │  │
   │  └──────────────┘  │
   └────────────────────┘
   ```

2. **ติดตั้งฐานยึด PCB:**
   - ใช้ Standoff ยกระดับ PCB จากพื้นกล่อง 10-15mm
   - ป้องกันความชื้น

3. **ติดตั้ง Cable Gland:**
   - สอดสาย USB ผ่าน Cable Gland
   - ขันให้แน่นเพื่อกันน้ำ

4. **ทา Silicone Sealant:**
   - ทารอบรู USB
   - ป้องกันน้ำรั่วซึม

---

### 4.2 การจัดวางอุปกรณ์ภายในกล่อง

```
View from Top:
┌────────────────────────────────────┐
│                                    │
│  [Antenna Area]                    │
│                                    │
│  ┌──────────────┐   ┌──────────┐  │
│  │   ESP32      │   │ SD Card  │  │
│  │   DevKit     │   │ Module   │  │
│  └──────────────┘   └──────────┘  │
│                                    │
│  ┌──────────────┐                  │
│  │   Battery    │   [LED Window]   │
│  │   (Optional) │       ●          │
│  └──────────────┘                  │
│                                    │
│  [Cable Entry] ●                   │
│                                    │
└────────────────────────────────────┘
```

**คำแนะนำ:**
- วาง ESP32 ให้ Antenna อยู่ด้านบน (รับสัญญาณดีที่สุด)
- หลีกเลี่ยงโลหะใกล้ Antenna
- เจาะรูเล็กๆ สำหรับ Status LED

---

## 5. การติดตั้งภาคสนาม

### 5.1 การเลือกตำแหน่งติดตั้ง

#### เกณฑ์การเลือกตำแหน่ง:

✅ **ควรเลือก:**
- พื้นที่โล่ง ไม่มีต้นไม้บังมาก
- สัญญาณ WiFi เข้าถึงได้ (ถ้าใช้ WiFi)
- ที่ตั้งสูงจากพื้น 2-3 เมตร
- มีแหล่งจ่ายไฟหรือพลังงานแสงอาทิตย์เพียงพอ
- ป้องกันน้ำฝนโดยตรง (ใต้ชายคา)

❌ **ไม่ควรเลือก:**
- ในอาคารที่มีผนังคอนกรีตหนา (สัญญาณไม่ผ่าน)
- ใกล้กับแหล่งสัญญาณรบกวน (หม้อแปลงไฟฟ้า)
- พื้นที่ที่มีอุณหภูมิสูงมาก (>60°C)
- ใต้แสงแดดจัด (กรณีไม่มี Solar Panel)

---

### 5.2 การติดตั้ง Solar Panel (Optional)

```
Installation Layout:
────────────────────

        Sun ☀️
         │
         ▼
   ┌──────────────┐
   │ Solar Panel  │  <- มุม 15-30° หันไปทางใต้
   │    6V/2W     │
   └──────┬───────┘
          │ Cable
          ▼
   ┌──────────────┐
   │  Charge      │
   │  Controller  │
   │  (TP4056)    │
   └──────┬───────┘
          │
          ▼
   ┌──────────────┐
   │  Battery     │
   │  3.7V 3000mAh│
   └──────┬───────┘
          │
          ▼
   ┌──────────────┐
   │  Buck Conv.  │
   │  (5V Output) │
   └──────┬───────┘
          │
          ▼
      ESP32 VIN
```

**ขั้นตอน:**
1. ติดตั้ง Solar Panel บนจุดที่ได้รับแสงแดดดีที่สุด
2. เชื่อมต่อกับ Charge Controller
3. ต่อ Battery เข้ากับ Charge Controller
4. ใช้ Buck Converter ลดแรงดันเป็น 5V
5. ต่อเข้า VIN ของ ESP32

---

### 5.3 การป้องกันน้ำและฝุ่น

```
Cross Section View:
───────────────────

  ┌─────────────────────────┐
  │  Waterproof Enclosure   │
  │  ┌───────────────────┐  │
  │  │ ESP32 + SD Card   │  │
  │  └───────────────────┘  │
  │                         │
  │  [Silica Gel Packet]    │  <- ดูดความชื้น
  │                         │
  └───────────┬─────────────┘
              │
         Cable Gland
              │
       [External Cable]
```

**คำแนะนำ:**
1. ใช้ซิลิกาเจล ดูดความชื้นภายในกล่อง
2. เปลี่ยนซิลิกาเจลทุก 3-6 เดือน
3. ตรวจสอบ Seal ของกล่องเป็นระยะ
4. ทำความสะอาดรอยฝุ่นที่ตัวกล่อง

---

## 6. Troubleshooting

### ปัญหา: SD Card ไม่ทำงาน

**อาการ:** `SD Card initialization failed!`

**แก้ไข:**
1. ✓ ตรวจสอบการต่อสาย (MOSI, MISO, SCK, CS)
2. ✓ ลอง Format SD Card เป็น FAT32
3. ✓ ทดสอบด้วย SD Card ใหม่
4. ✓ ลดความยาวสาย (<20cm)
5. ✓ เพิ่ม Capacitor 10µF ที่ VCC-GND ของ SD Module

---

### ปัญหา: WiFi ไม่เชื่อมต่อ

**อาการ:** `WiFi Connection Failed!`

**แก้ไข:**
1. ✓ ตรวจสอบ SSID และ Password
2. ✓ ใช้ WiFi 2.4GHz (ไม่ใช่ 5GHz)
3. ✓ ตรวจสอบสัญญาณ WiFi ในพื้นที่
4. ✓ ลองเปลี่ยนช่องสัญญาณ WiFi Router
5. ✓ เพิ่ม External Antenna

---

### ปัญหา: ระบบรีสตาร์ตบ่อย

**อาการ:** ESP32 รีสตาร์ตทุก 5-10 วินาที

**แก้ไข:**
1. ✓ ตรวจสอบแหล่งจ่ายไฟ (ต้องให้กระแสอย่างน้อย 500mA)
2. ✓ เพิ่ม Capacitor 100µF ที่ VIN-GND
3. ✓ ตรวจสอบว่าไม่มีขา GPIO short
4. ✓ ลองใช้ USB Power Bank แทน Adapter

---

### ปัญหา: MQTT ไม่เชื่อมต่อ

**อาการ:** `MQTT Connection Failed! State: -2`

**แก้ไข:**
1. ✓ ตรวจสอบ MQTT Broker Address
2. ✓ ลอง Ping Broker จาก PC
3. ✓ ใช้ Public Broker ทดสอบ (broker.hivemq.com)
4. ✓ เพิ่มค่า Buffer Size: `mqttClient.setBufferSize(1024);`

---

### ปัญหา: อ่านเวลาไม่ถูกต้อง

**อาการ:** Timestamp เป็น `1970-01-01`

**แก้ไข:**
1. ✓ ตรวจสอบการเชื่อมต่ออินเทอร์เน็ต
2. ✓ เปลี่ยน NTP Server เป็น `time.google.com`
3. ✓ ตั้งค่า GMT Offset ให้ถูกต้อง
4. ✓ เพิ่ม RTC Module สำหรับเวลาที่แม่นยำ

---

## 📞 ติดต่อสอบถาม

หากมีปัญหาหรือข้อสงสัย กรุณาติดต่อ:
- GitHub Issues: [Repository Link]
- Email: [Your Email]
- Forum: [Community Forum]

---

**เอกสารนี้อัพเดทล่าสุด:** 12 ธันวาคม 2025
**เวอร์ชัน:** 1.0
