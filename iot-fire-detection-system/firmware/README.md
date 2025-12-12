# ESP32 Fire Detection System - Firmware Guide

## ภาพรวม

Firmware นี้พัฒนาสำหรับ ESP32 เพื่อสร้างระบบตรวจสอบพื้นที่การเผาไหม้แบบเรียลไทม์ โดยจำลองการรับข้อมูลจากดาวเทียมตรวจจับความร้อน และส่งการแจ้งเตือนผ่าน MQTT Protocol

---

## คุณสมบัติหลัก

- ✅ จำลองข้อมูลดาวเทียมตรวจจับจุดร้อน (Hotspot Detection)
- ✅ ตรวจจับพื้นที่เผาไหม้ภายในรัศมี 10 กิโลเมตร
- ✅ ส่งการแจ้งเตือนผ่าน MQTT พร้อมข้อมูลละเอียด
- ✅ บันทึกข้อมูลลง SD Card และ Internal Flash
- ✅ Auto-reconnect สำหรับ WiFi และ MQTT
- ✅ Heartbeat monitoring
- ✅ ซิงค์เวลาด้วย NTP
- ✅ Buffer mechanism สำหรับข้อมูลที่ส่งไม่สำเร็จ

---

## ข้อกำหนดฮาร์ดแวร์

### อุปกรณ์ที่จำเป็น:
1. **ESP32 Development Board** (ESP32-WROOM-32 หรือเทียบเท่า)
2. **MicroSD Card Module** (SPI Interface)
3. **MicroSD Card** (8-32 GB, Class 10)
4. **สายจ่ายไฟ USB** (5V/2A)

### อุปกรณ์เสริม (Optional):
- RTC Module (DS3231) - สำหรับเวลาที่แม่นยำเมื่อไม่มีอินเทอร์เน็ต
- GPS Module (NEO-6M) - สำหรับตำแหน่งที่แม่นยำของอุปกรณ์
- Battery และ Solar Panel - สำหรับติดตั้งในพื้นที่ห่างไกล
- Status LED และ Buzzer - สำหรับแสดงสถานะการทำงาน

---

## การเชื่อมต่อฮาร์ดแวร์

### SD Card Module Connection:

```
ESP32          SD Card Module
-------------------------------
GPIO 23  ----> MOSI
GPIO 19  ----> MISO
GPIO 18  ----> SCK
GPIO 5   ----> CS
3.3V     ----> VCC
GND      ----> GND
```

### Status LED (Optional):

```
ESP32          LED
-------------------------------
GPIO 2   ----> Anode (+)
GND      ----> Cathode (-) ผ่าน resistor 220Ω
```

---

## การติดตั้ง

### 1. ติดตั้ง Arduino IDE

ดาวน์โหลดและติดตั้ง Arduino IDE จาก: https://www.arduino.cc/en/software

### 2. ติดตั้ง ESP32 Board Support

1. เปิด Arduino IDE
2. ไปที่ `File` > `Preferences`
3. เพิ่ม URL นี้ใน "Additional Board Manager URLs":
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
4. ไปที่ `Tools` > `Board` > `Boards Manager`
5. ค้นหา "ESP32" และติดตั้ง "esp32 by Espressif Systems"

### 3. ติดตั้ง Libraries ที่จำเป็น

ติดตั้งผ่าน `Sketch` > `Include Library` > `Manage Libraries`:

- **PubSubClient** (by Nick O'Leary) - สำหรับ MQTT
- **ArduinoJson** (by Benoit Blanchon) - สำหรับ JSON parsing
- **SD** (Built-in) - สำหรับ SD Card

### 4. Configuration

1. แก้ไขไฟล์ `config.h` หรือแก้ไขตรงๆ ใน `fire_detection_esp32.ino`:

```cpp
// WiFi Settings
const char* WIFI_SSID = "Your_WiFi_Name";
const char* WIFI_PASSWORD = "Your_WiFi_Password";

// Device Location (ใส่พิกัดจริงของที่ติดตั้ง)
const float BASE_LATITUDE = 13.7563;
const float BASE_LONGITUDE = 100.5018;

// MQTT Broker (สามารถใช้ public broker หรือติดตั้งเอง)
const char* MQTT_SERVER = "broker.hivemq.com";
```

### 5. Upload Firmware

1. เชื่อมต่อ ESP32 กับคอมพิวเตอร์
2. เลือก Board: `Tools` > `Board` > `ESP32 Dev Module`
3. เลือก Port: `Tools` > `Port` > เลือก COM port ของ ESP32
4. กด `Upload` (Ctrl+U)

---

## การใช้งาน

### การเริ่มต้นระบบ

1. เปิด Serial Monitor (`Tools` > `Serial Monitor`) ที่ baud rate 115200
2. Reset ESP32 (กดปุ่ม EN)
3. สังเกตข้อความ:
   ```
   ========================================
   ESP32 Fire Detection System Starting...
   ========================================

   Connecting to WiFi: Your_WiFi_Name
   ✓ WiFi Connected!
   IP Address: 192.168.1.xxx

   Synchronizing time with NTP...
   ✓ Time synchronized!

   Initializing SD Card...
   ✓ SD Card initialized!

   Connecting to MQTT Broker: broker.hivemq.com
   ✓ MQTT Connected!
   Subscribed to: fire-detection/config/ESP32_001

   ========================================
   System Ready!
   ========================================
   ```

### การตรวจสอบการทำงาน

ระบบจะทำการสแกนทุก 5 นาที และแสดงผลใน Serial Monitor:

```
--- Starting Fire Detection Scan ---
🔥 FIRE DETECTED within 10km radius!
Location: 13.7620, 100.5100
Temperature: 385.5 K
Distance: 0.82 km
✓ Alert saved to SD Card buffer
✓ Alert published to MQTT!
```

---

## MQTT Topics และ Payload

### 1. Alert Topic
**Topic:** `fire-detection/alerts/ESP32_001`

**Payload Example:**
```json
{
  "device_id": "ESP32_001",
  "timestamp": "2025-12-12T14:30:00Z",
  "location": {
    "latitude": 13.7563,
    "longitude": 100.5018,
    "radius_km": 10
  },
  "hotspot": {
    "latitude": 13.7620,
    "longitude": 100.5100,
    "temperature": 385.5,
    "confidence": 92
  },
  "alert_level": "high",
  "distance_km": 0.82
}
```

### 2. Status Topic (Heartbeat)
**Topic:** `fire-detection/status/ESP32_001`

**Payload Example:**
```json
{
  "device_id": "ESP32_001",
  "timestamp": "2025-12-12T14:31:00Z",
  "status": "online",
  "wifi_rssi": -45,
  "buffered_alerts": 0,
  "free_heap": 245632,
  "uptime_ms": 3600000
}
```

### 3. Config Topic (Subscribe)
**Topic:** `fire-detection/config/ESP32_001`

สำหรับการ remote configuration (สามารถขยายได้ในอนาคต)

---

## การทดสอบด้วย MQTT Client

### ใช้ MQTT Explorer (แนะนำ)

1. ดาวน์โหลด: http://mqtt-explorer.com/
2. เชื่อมต่อไปยัง broker เดียวกับที่ตั้งค่าใน firmware
3. Subscribe ไปยัง `fire-detection/#`
4. สังเกต messages ที่เข้ามา

### ใช้ mosquitto_sub (Command Line)

```bash
mosquitto_sub -h broker.hivemq.com -t "fire-detection/#" -v
```

---

## การจัดการข้อมูลใน SD Card

### โครงสร้างไฟล์:

```
/
├── fire_log.txt      # Log file ทั่วไป
└── buffer.json       # Buffer สำหรับ alerts ที่ส่งไม่สำเร็จ
```

### การดู Log File:

1. ถอด SD Card จาก ESP32
2. เสียบเข้า Card Reader
3. เปิดไฟล์ด้วย Text Editor

**ตัวอย่าง Log:**
```
[2025-12-12T14:30:00Z] === System Started ===
[2025-12-12T14:35:00Z] Alert published: {"device_id":"ESP32_001",...}
[2025-12-12T14:40:00Z] Alert buffered: 1 total
```

---

## Troubleshooting

### ปัญหา: WiFi ไม่เชื่อมต่อ
**แก้ไข:**
- ตรวจสอบ SSID และ Password
- ตรวจสอบว่า WiFi เป็น 2.4GHz (ESP32 ไม่รองรับ 5GHz)
- ลองเพิ่มระยะเวลา timeout ใน `setupWiFi()`

### ปัญหา: MQTT ไม่เชื่อมต่อ
**แก้ไข:**
- ตรวจสอบว่า broker address ถูกต้อง
- ลอง ping broker จากคอมพิวเตอร์
- ตรวจสอบ firewall
- ใช้ public broker เช่น `broker.hivemq.com` เพื่อทดสอบ

### ปัญหา: SD Card ไม่ทำงาน
**แก้ไข:**
- ตรวจสอบการเชื่อมต่อสาย
- ลอง format SD Card เป็น FAT32
- ลองใช้ SD Card ใหม่ (บางรุ่นไม่รองรับ)
- ตรวจสอบว่า CS_PIN ถูกต้อง

### ปัญหา: เวลาไม่ถูกต้อง
**แก้ไข:**
- ตรวจสอบการเชื่อมต่ออินเทอร์เน็ต
- เปลี่ยน NTP_SERVER เป็น `time.google.com`
- ตั้งค่า GMT_OFFSET_SEC ให้ถูกต้อง (Thailand = 25200)

---

## การปรับแต่งและขยายความสามารถ

### 1. เปลี่ยนช่วงเวลาในการสแกน

```cpp
const unsigned long SCAN_INTERVAL = 180000;  // เปลี่ยนเป็น 3 นาที
```

### 2. ปรับรัศมีการตรวจจับ

```cpp
const float DETECTION_RADIUS_KM = 15.0;  // เพิ่มเป็น 15 กม.
```

### 3. เพิ่ม Buzzer เตือน

```cpp
#define BUZZER_PIN 4

void setup() {
  pinMode(BUZZER_PIN, OUTPUT);
}

// เมื่อตรวจพบไฟ
void alertBuzzer() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(1000);
  digitalWrite(BUZZER_PIN, LOW);
}
```

### 4. เชื่อมต่อกับ Real Satellite API

แทนที่ฟังก์ชัน `simulateSatelliteData()` ด้วยการเรียก NASA FIRMS API:

```cpp
#include <HTTPClient.h>

HotspotData fetchRealSatelliteData() {
  HTTPClient http;
  String url = "https://firms.modaps.eosdis.nasa.gov/api/...";
  http.begin(url);
  int httpCode = http.GET();

  if (httpCode > 0) {
    String payload = http.getString();
    // Parse JSON และแปลงเป็น HotspotData
  }
  http.end();
}
```

---

## Security Best Practices

1. **อย่า hard-code credentials:** ใช้ Preferences หรือ SD Card เก็บ config
2. **ใช้ MQTT over TLS:** เปลี่ยน port เป็น 8883 และเพิ่ม certificate
3. **Enable Secure Boot:** ป้องกันการโหลด firmware ที่ไม่ได้รับอนุญาต
4. **เข้ารหัสข้อมูลใน SD Card:** ใช้ library เช่น mbedTLS

---

## Performance Optimization

1. **ลด Scan Interval:** หากไม่จำเป็นต้องเรียลไทม์มาก
2. **ใช้ Deep Sleep:** เมื่ออุปกรณ์ใช้แบตเตอรี่
3. **Optimize JSON:** ลดขนาด payload ถ้าเป็นไปได้
4. **Batch Publishing:** รวม alerts หลายตัวส่งพร้อมกัน

---

## License

MIT License - Feel free to use and modify

---

## Support

สำหรับคำถามและปัญหา:
- GitHub Issues: [your-repo-link]
- Email: [your-email]

---

**Version:** 1.0
**Last Updated:** 2025-12-12
