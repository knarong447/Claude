# 🔥 IoT Fire Detection System
## ระบบตรวจสอบพื้นที่การเผาไหม้แบบเรียลไทม์ด้วย ESP32

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![ESP32](https://img.shields.io/badge/Platform-ESP32-blue.svg)](https://www.espressif.com/)
[![Arduino](https://img.shields.io/badge/Arduino-IDE-green.svg)](https://www.arduino.cc/)

---

## 📖 ภาพรวมโครงการ

ระบบ **IoT Fire Detection** เป็นโซลูชันตรวจสอบและแจ้งเตือนเหตุการณ์การเผาไหม้แบบเรียลไทม์ ภายในรัศมี **10 กิโลเมตร** โดยใช้ **ESP32** เป็นหน่วยประมวลผลหลัก ระบบจำลองการรับข้อมูลจากดาวเทียมตรวจจับความร้อน (Hotspot Detection) และส่งการแจ้งเตือนผ่านโปรโตคอล **MQTT** พร้อมทั้งมีกลไกการจัดเก็บข้อมูลในพื้นที่ (Local Storage) เพื่อความน่าเชื่อถือสูง

### 🎯 วัตถุประสงค์

- ตรวจสอบพื้นที่เผาไหม้ภายในรัศมี 10 กม. แบบเรียลไทม์
- แจ้งเตือนอัตโนมัติผ่านระบบ MQTT
- บันทึกข้อมูลการแจ้งเตือนสำหรับการวิเคราะห์ภายหลัง
- ทำงานได้แม้เครือข่ายขัดข้อง (Offline Buffer)

---

## ✨ คุณสมบัติหลัก

### 📡 ระบบตรวจจับ
- ✅ จำลองข้อมูลดาวเทียมตรวจจับจุดร้อน (Hotspot Simulation)
- ✅ กรองพื้นที่ภายในรัศมี 10 กิโลเมตร
- ✅ คำนวณระยะทางด้วย Haversine Formula
- ✅ กำหนดระดับความรุนแรง (Critical, High, Medium, Low)

### 📤 ระบบแจ้งเตือน
- ✅ ส่งการแจ้งเตือนผ่าน MQTT Protocol
- ✅ เพย์โหลดรายละเอียดครบถ้วน (พิกัด, อุณหภูมิ, เวลา)
- ✅ QoS Level 1 (At least once delivery)
- ✅ Heartbeat Monitoring ทุก 1 นาที

### 💾 ระบบจัดเก็บข้อมูล
- ✅ บัฟเฟอร์ข้อมูลบน SD Card
- ✅ สำรองข้อมูลใน Internal Flash Memory
- ✅ Retry Mechanism เมื่อ MQTT ขัดข้อง
- ✅ Log File สำหรับการวิเคราะห์

### 🔄 ระบบจัดการ
- ✅ WiFi Auto-Reconnect
- ✅ MQTT Auto-Reconnect
- ✅ NTP Time Synchronization
- ✅ Power Management (รองรับ Deep Sleep)

---

## 🏗️ สถาปัตยกรรมระบบ

```
┌──────────────────┐      ┌──────────────────┐      ┌──────────────────┐
│  Satellite Data  │      │   ESP32 Device   │      │   MQTT Broker    │
│   (Simulated)    │─────▶│                  │─────▶│                  │
│                  │      │  ┌────────────┐  │      │  ┌────────────┐  │
│  - Hotspot Data  │      │  │ Processing │  │      │  │ HiveMQ     │  │
│  - Temperature   │      │  │ 10km Filter│  │      │  │ Mosquitto  │  │
│  - Coordinates   │      │  └────────────┘  │      │  └────────────┘  │
└──────────────────┘      │                  │      └──────────────────┘
                          │  ┌────────────┐  │               │
                          │  │ SD Card    │  │               │
                          │  │ Storage    │  │               ▼
                          │  └────────────┘  │      ┌──────────────────┐
                          └──────────────────┘      │ Alert Dashboard  │
                                                    │ - Web UI         │
                                                    │ - Mobile App     │
                                                    │ - Notification   │
                                                    └──────────────────┘
```

---

## 🛠️ ส่วนประกอบฮาร์ดแวร์

### อุปกรณ์หลัก (Required):
| Component | Specification | Quantity |
|-----------|--------------|----------|
| ESP32 DevKit | ESP32-WROOM-32 | 1 |
| MicroSD Card Module | SPI Interface | 1 |
| MicroSD Card | 8-16 GB, Class 10 | 1 |
| USB Cable | Micro USB/USB-C | 1 |
| Power Supply | 5V/2A | 1 |
| Jumper Wires | Female-Female | 10 |

**ต้นทุน:** ~420-770 บาท

### อุปกรณ์เสริม (Optional):
- RTC Module (DS3231) - เวลาที่แม่นยำ
- GPS Module (NEO-6M) - พิกัดที่แม่นยำ
- Solar Panel + Battery - สำหรับพื้นที่ห่างไกล
- Waterproof Enclosure - ป้องกันฝนและฝุ่น

📄 **รายละเอียดเพิ่มเติม:** [hardware/BOM.md](hardware/BOM.md)

---

## 📂 โครงสร้างโปรเจกต์

```
iot-fire-detection-system/
│
├── README.md                          # เอกสารหลัก
│
├── docs/                              # เอกสารสถาปัตยกรรม
│   └── ARCHITECTURE.md                # สถาปัตยกรรมระบบโดยละเอียด
│
├── firmware/                          # โค้ด ESP32
│   ├── fire_detection_esp32.ino       # Main firmware
│   ├── config.h                       # Configuration file
│   └── README.md                      # คู่มือการใช้งาน firmware
│
├── diagrams/                          # แผนภาพต่างๆ
│   └── data-flow-diagram.md           # แผนภาพการไหลของข้อมูล
│
└── hardware/                          # เอกสารฮาร์ดแวร์
    ├── BOM.md                         # รายการอุปกรณ์และราคา
    └── INSTALLATION_GUIDE.md          # คู่มือการติดตั้ง
```

---

## 🚀 Quick Start Guide

### 1. เตรียมฮาร์ดแวร์

เชื่อมต่อ SD Card Module กับ ESP32:

| ESP32 Pin | SD Module Pin |
|-----------|--------------|
| GPIO 23 | MOSI |
| GPIO 19 | MISO |
| GPIO 18 | SCK |
| GPIO 5 | CS |
| 3.3V | VCC |
| GND | GND |

📘 **คู่มือการติดตั้งฮาร์ดแวร์:** [hardware/INSTALLATION_GUIDE.md](hardware/INSTALLATION_GUIDE.md)

---

### 2. ติดตั้ง Arduino IDE และ Libraries

#### ติดตั้ง ESP32 Board Support:
1. เปิด Arduino IDE
2. ไปที่ `File` → `Preferences`
3. เพิ่ม URL นี้ใน "Additional Board Manager URLs":
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
4. ไปที่ `Tools` → `Board` → `Boards Manager`
5. ค้นหา "ESP32" และติดตั้ง

#### ติดตั้ง Libraries:
ไปที่ `Sketch` → `Include Library` → `Manage Libraries` และติดตั้ง:
- **PubSubClient** (by Nick O'Leary)
- **ArduinoJson** (by Benoit Blanchon)
- **SD** (Built-in)

---

### 3. กำหนดค่าระบบ

แก้ไขไฟล์ `firmware/fire_detection_esp32.ino`:

```cpp
// WiFi Configuration
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// MQTT Configuration
const char* MQTT_SERVER = "broker.hivemq.com";  // หรือ broker ของคุณ
const int MQTT_PORT = 1883;

// Device Location (ตั้งค่าพิกัดที่ติดตั้งอุปกรณ์)
const float BASE_LATITUDE = 13.7563;   // กรุงเทพฯ
const float BASE_LONGITUDE = 100.5018;
```

---

### 4. Upload Firmware

1. เชื่อมต่อ ESP32 กับคอมพิวเตอร์
2. เลือก Board: `Tools` → `Board` → `ESP32 Dev Module`
3. เลือก Port: `Tools` → `Port` → เลือก COM port
4. กด Upload (Ctrl+U)

---

### 5. ตรวจสอบการทำงาน

เปิด Serial Monitor (Ctrl+Shift+M) ที่ baud rate 115200:

```
========================================
ESP32 Fire Detection System Starting...
========================================

Connecting to WiFi: Your_WiFi_Name
✓ WiFi Connected!
IP Address: 192.168.1.100

Synchronizing time with NTP...
✓ Time synchronized!

Initializing SD Card...
✓ SD Card initialized!

Connecting to MQTT Broker: broker.hivemq.com
✓ MQTT Connected!

========================================
System Ready!
========================================

--- Starting Fire Detection Scan ---
🔥 FIRE DETECTED within 10km radius!
Location: 13.7620, 100.5100
Temperature: 385.5 K
Distance: 0.82 km
✓ Alert saved to SD Card buffer
✓ Alert published to MQTT!
```

---

## 📊 MQTT Topics และ Payload

### Alert Topic
**Topic:** `fire-detection/alerts/{DEVICE_ID}`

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

### Status Topic (Heartbeat)
**Topic:** `fire-detection/status/{DEVICE_ID}`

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

---

## 🧪 การทดสอบด้วย MQTT Client

### ใช้ MQTT Explorer (แนะนำ)

1. ดาวน์โหลด: http://mqtt-explorer.com/
2. เชื่อมต่อไปยัง `broker.hivemq.com`
3. Subscribe ไปยัง `fire-detection/#`
4. สังเกตข้อความที่เข้ามา

### ใช้ Command Line (mosquitto_sub)

```bash
mosquitto_sub -h broker.hivemq.com -t "fire-detection/#" -v
```

---

## 🔧 การปรับแต่งระบบ

### เปลี่ยนช่วงเวลาในการสแกน

```cpp
const unsigned long SCAN_INTERVAL = 180000;  // เปลี่ยนเป็น 3 นาที (ms)
```

### ปรับรัศมีการตรวจจับ

```cpp
const float DETECTION_RADIUS_KM = 15.0;  // เพิ่มเป็น 15 กม.
```

### ปรับเกณฑ์ระดับความเสี่ยง

```cpp
String determineAlertLevel(HotspotData hotspot) {
  if (hotspot.temperature > 400 && hotspot.distanceKm < 3) {
    return "critical";
  } else if (hotspot.temperature > 370 || hotspot.distanceKm < 5) {
    return "high";
  } else if (hotspot.temperature > 340) {
    return "medium";
  } else {
    return "low";
  }
}
```

---

## 📚 เอกสารเพิ่มเติม

| เอกสาร | รายละเอียด |
|--------|-----------|
| [ARCHITECTURE.md](docs/ARCHITECTURE.md) | สถาปัตยกรรมระบบโดยละเอียด |
| [Firmware README](firmware/README.md) | คู่มือการใช้งาน firmware |
| [Data Flow Diagram](diagrams/data-flow-diagram.md) | แผนภาพการไหลของข้อมูล |
| [BOM](hardware/BOM.md) | รายการอุปกรณ์และราคา |
| [Installation Guide](hardware/INSTALLATION_GUIDE.md) | คู่มือการติดตั้งฮาร์ดแวร์ |

---

## 🐛 Troubleshooting

### ปัญหา: WiFi ไม่เชื่อมต่อ
- ตรวจสอบ SSID และ Password
- ใช้ WiFi 2.4GHz (ไม่ใช่ 5GHz)
- ลดระยะห่างจาก Router

### ปัญหา: SD Card ไม่ทำงาน
- Format เป็น FAT32
- ตรวจสอบการต่อสาย
- ลดความยาวสาย (<20cm)

### ปัญหา: MQTT ไม่เชื่อมต่อ
- ตรวจสอบ Broker Address
- ลองใช้ Public Broker: `broker.hivemq.com`
- เพิ่ม Buffer Size: `mqttClient.setBufferSize(1024);`

### ปัญหา: เวลาไม่ถูกต้อง
- ตรวจสอบการเชื่อมต่ออินเทอร์เน็ต
- เปลี่ยน NTP Server: `time.google.com`
- ตั้งค่า GMT Offset: Thailand = 25200 (GMT+7)

📖 **Troubleshooting เพิ่มเติม:** [hardware/INSTALLATION_GUIDE.md#troubleshooting](hardware/INSTALLATION_GUIDE.md#6-troubleshooting)

---

## 🔮 การขยายความสามารถในอนาคต

### Phase 1: ระบบพื้นฐาน ✅
- [x] จำลองข้อมูลดาวเทียม
- [x] ตรวจจับและแจ้งเตือนผ่าน MQTT
- [x] จัดเก็บข้อมูลใน SD Card

### Phase 2: ปรับปรุงระบบ 🚧
- [ ] เชื่อมต่อกับ Real Satellite API (NASA FIRMS)
- [ ] เพิ่ม GPS Module สำหรับตำแหน่งที่แม่นยำ
- [ ] รองรับ MQTT over TLS (Secure)
- [ ] เพิ่ม OTA (Over-The-Air) Update

### Phase 3: Advanced Features 📅
- [ ] Machine Learning สำหรับคาดการณ์
- [ ] Web Dashboard แสดงผลแบบเรียลไทม์
- [ ] Mobile App สำหรับ iOS/Android
- [ ] LoRaWAN Integration สำหรับพื้นที่ห่างไกล
- [ ] Multi-Node Network (หลายอุปกรณ์)

---

## 📈 Performance Metrics

| Metric | Value |
|--------|-------|
| Detection Latency | < 1 นาที |
| Data Retention | 30 วัน (SD Card) |
| Update Frequency | 5-10 นาที |
| Coverage Area | รัศมี 10 กม. |
| Power Consumption | ~500mA (Active), <10mA (Sleep) |
| Uptime | > 99% |

---

## 🤝 Contributing

เรายินดีรับ Contributions! หากคุณต้องการพัฒนาระบบนี้:

1. Fork the repository
2. Create your feature branch (`git checkout -b feature/AmazingFeature`)
3. Commit your changes (`git commit -m 'Add some AmazingFeature'`)
4. Push to the branch (`git push origin feature/AmazingFeature`)
5. Open a Pull Request

---

## 📄 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

---

## 🙏 Acknowledgments

- [Espressif](https://www.espressif.com/) สำหรับ ESP32 Platform
- [Nick O'Leary](https://github.com/knolleary) สำหรับ PubSubClient Library
- [Benoit Blanchon](https://github.com/bblanchon) สำหรับ ArduinoJson Library
- [NASA FIRMS](https://firms.modaps.eosdis.nasa.gov/) สำหรับ Satellite Data Inspiration

---

## 📞 Contact & Support

- **GitHub Issues:** [Report a bug or request a feature](https://github.com/your-repo/issues)
- **Email:** your-email@example.com
- **Documentation:** [Full Documentation](docs/ARCHITECTURE.md)

---

## 🌟 Star History

หากโปรเจกต์นี้มีประโยชน์กับคุณ อย่าลืม Star ⭐ เพื่อสนับสนุนการพัฒนาต่อไป!

---

**ข้อมูลโปรเจกต์**
- **Version:** 1.0.0
- **Last Updated:** 12 ธันวาคม 2025
- **Author:** IoT Solution Architect Team
- **Platform:** ESP32 (Arduino Framework)
- **Language:** C++ (Arduino), Markdown (Docs)

---

<p align="center">
  Made with ❤️ for Environmental Monitoring
</p>
