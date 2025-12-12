# สถาปัตยกรรมระบบตรวจสอบพื้นที่การเผาไหม้แบบเรียลไทม์
## IoT Fire Detection System Architecture

## ภาพรวมระบบ (System Overview)

ระบบนี้ออกแบบมาเพื่อตรวจสอบและแจ้งเตือนเหตุการณ์การเผาไหม้แบบเรียลไทม์ภายในรัศมี 10 กิโลเมตร โดยใช้ ESP32 เป็นหน่วยประมวลผลหลักในการจำลองการรับข้อมูลดาวเทียมตรวจจับความร้อน และส่งการแจ้งเตือนผ่านโปรโตคอล MQTT

---

## สถาปัตยกรรมระดับสูง (High-Level Architecture)

```
┌─────────────────────────────────────────────────────────────────┐
│                   ระบบตรวจสอบการเผาไหม้                         │
│                 (Fire Detection System)                          │
└─────────────────────────────────────────────────────────────────┘

┌──────────────────┐      ┌──────────────────┐      ┌──────────────────┐
│  ข้อมูลดาวเทียม  │      │   ESP32 Device   │      │   MQTT Broker    │
│  (Simulated)     │─────▶│                  │─────▶│                  │
│  - Hotspot Data  │      │  - Data Process  │      │  - Mosquitto     │
│  - Temperature   │      │  - Local Storage │      │  - CloudMQTT     │
│  - Coordinates   │      │  - WiFi Module   │      │                  │
└──────────────────┘      └──────────────────┘      └──────────────────┘
                                   │                         │
                                   │                         │
                                   ▼                         ▼
                          ┌──────────────────┐      ┌──────────────────┐
                          │   SD Card/Flash  │      │  Alert Dashboard │
                          │   - Buffer Data  │      │  - Web UI        │
                          │   - Logging      │      │  - Mobile App    │
                          └──────────────────┘      │  - Notification  │
                                                     └──────────────────┘
```

---

## ส่วนประกอบหลักของระบบ (Core Components)

### 1. **ESP32 Microcontroller Unit**
- **หน้าที่หลัก:**
  - จำลองการรับข้อมูลดาวเทียมตรวจจับความร้อน (Hotspot Detection)
  - ประมวลผลข้อมูลและคำนวณพื้นที่การเผาไหม้ภายในรัศมี 10 กม.
  - บัฟเฟอร์ข้อมูลในหน่วยความจำภายใน (Local Storage)
  - เชื่อมต่อ WiFi และส่งข้อมูลผ่าน MQTT Protocol

- **คุณสมบัติที่ใช้:**
  - Dual-core CPU (240 MHz)
  - WiFi 802.11 b/g/n
  - SPI Interface (สำหรับ SD Card)
  - RTC (Real-Time Clock)
  - 520 KB SRAM

### 2. **Sensor Simulation Module**
- จำลองข้อมูลที่ได้จากดาวเทียม (เช่น MODIS, VIIRS)
- สร้างข้อมูล Hotspot ภายในรัศมี 10 กม.
- ข้อมูลที่จำลอง:
  - พิกัดทางภูมิศาสตร์ (Latitude, Longitude)
  - อุณหภูมิความสว่าง (Brightness Temperature)
  - ค่าความเชื่อมั่น (Confidence Level)
  - เวลาที่ตรวจพบ (Detection Timestamp)

### 3. **Local Storage System**
- **SD Card Module (แนะนำ):**
  - ความจุ: 4-32 GB
  - อินเทอร์เฟซ: SPI
  - ใช้บันทึกข้อมูลก่อนส่ง MQTT
  - เก็บ Log File สำหรับการวิเคราะห์

- **Internal Flash Memory (สำรอง):**
  - ใช้เมื่อ SD Card ไม่พร้อมใช้งาน
  - จำกัดขนาดที่เก็บได้

### 4. **MQTT Communication Layer**
- **Protocol:** MQTT v3.1.1/v5.0
- **QoS Level:** 1 (At least once delivery)
- **Topics Structure:**
  ```
  fire-detection/
  ├── alerts/{device_id}
  ├── status/{device_id}
  └── logs/{device_id}
  ```

- **Payload Format (JSON):**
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
      "temperature": 345.5,
      "confidence": 85
    },
    "alert_level": "high",
    "distance_km": 0.8
  }
  ```

### 5. **Power Management**
- แหล่งจ่ายไฟ: 5V/2A (USB) หรือ Solar Panel + Battery
- Deep Sleep Mode เมื่อไม่มีข้อมูล
- Wake-up Timer: ทุก 5-10 นาที

---

## Data Flow Architecture

```
┌─────────────────────────────────────────────────────────────────────┐
│                        ESP32 Firmware Flow                          │
└─────────────────────────────────────────────────────────────────────┘

  START
    │
    ▼
┌─────────────────┐
│ Initialize      │
│ - WiFi          │
│ - MQTT Client   │
│ - SD Card       │
│ - RTC           │
└────────┬────────┘
         │
         ▼
┌─────────────────┐
│ Simulate        │◄───────────┐
│ Satellite Data  │            │
│ (Every 5 min)   │            │
└────────┬────────┘            │
         │                     │
         ▼                     │
┌─────────────────┐            │
│ Process Data    │            │
│ - Filter 10km   │            │
│ - Calculate     │            │
└────────┬────────┘            │
         │                     │
         ▼                     │
    ┌────────┐                │
    │ Fire?  │ No             │
    └────┬───┘                │
         │ Yes                │
         ▼                     │
┌─────────────────┐            │
│ Save to Buffer  │            │
│ (SD Card/Flash) │            │
└────────┬────────┘            │
         │                     │
         ▼                     │
    ┌────────┐                │
    │ WiFi?  │ No ─────────────┤
    └────┬───┘                │
         │ Yes                │
         ▼                     │
┌─────────────────┐            │
│ Publish MQTT    │            │
│ - Alert Topic   │            │
└────────┬────────┘            │
         │                     │
         ▼                     │
┌─────────────────┐            │
│ Clear Buffer    │            │
└────────┬────────┘            │
         │                     │
         ▼                     │
┌─────────────────┐            │
│ Deep Sleep      │            │
│ (Energy Save)   │            │
└────────┬────────┘            │
         │                     │
         └─────────────────────┘
```

---

## Hardware Components (ส่วนประกอบฮาร์ดแวร์)

### Required Components:

| Component | Specification | Quantity | Purpose |
|-----------|---------------|----------|---------|
| ESP32 DevKit | ESP32-WROOM-32 | 1 | หน่วยประมวลผลหลัก |
| MicroSD Card Module | SPI Interface | 1 | จัดเก็บข้อมูลภายใน |
| MicroSD Card | 8-16 GB, Class 10 | 1 | Storage Media |
| RTC Module | DS3231 (I2C) | 1 | เวลาที่แม่นยำ |
| Power Supply | 5V/2A USB | 1 | แหล่งจ่ายไฟ |
| WiFi Antenna | 2.4GHz (Optional) | 1 | เพิ่มสัญญาณ WiFi |

### Optional Components:

| Component | Specification | Purpose |
|-----------|---------------|---------|
| Solar Panel | 6V/2W | พลังงานทางเลือก |
| Li-ion Battery | 3.7V/5000mAh | สำรองไฟ |
| Battery Management | TP4056 + Protection | ป้องกันแบตเตอรี่ |
| GPS Module | NEO-6M | ตำแหน่งอุปกรณ์แม่นยำ |
| Status LED | RGB LED | แสดงสถานะการทำงาน |

---

## Communication Protocol Details

### MQTT Configuration:
```cpp
const char* mqtt_server = "broker.hivemq.com"; // หรือ broker ที่คุณเลือก
const int mqtt_port = 1883;
const char* mqtt_user = "your_username";
const char* mqtt_pass = "your_password";
const char* mqtt_client_id = "ESP32_Fire_Detection_001";
```

### Topic Subscription:
```
fire-detection/alerts/ESP32_001 (Publish)
fire-detection/config/ESP32_001 (Subscribe - สำหรับ Remote Config)
fire-detection/status/ESP32_001 (Publish - Heartbeat)
```

### QoS Strategy:
- **QoS 0:** Status/Heartbeat messages
- **QoS 1:** Fire Alert messages (ต้องการ acknowledgment)
- **QoS 2:** Critical system errors

---

## Security Considerations

1. **MQTT Security:**
   - ใช้ TLS/SSL encryption (Port 8883)
   - Username/Password authentication
   - Certificate-based authentication (แนะนำสำหรับ Production)

2. **Data Security:**
   - เข้ารหัสข้อมูลใน SD Card (Optional)
   - Secure Boot บน ESP32
   - OTA Update ผ่าน HTTPS

3. **Network Security:**
   - WPA2/WPA3 WiFi encryption
   - MAC Address filtering
   - Network isolation

---

## Performance Metrics

### ข้อกำหนดระบบ:
- **Detection Latency:** < 1 นาทีจากการตรวจพบจนถึงการแจ้งเตือน
- **Data Retention:** เก็บข้อมูลใน SD Card อย่างน้อย 30 วัน
- **Update Frequency:** ตรวจสอบข้อมูลใหม่ทุก 5-10 นาที
- **Coverage Area:** รัศมี 10 กิโลเมตรจากจุดติดตั้ง
- **Power Consumption:** < 500mA (Active), < 10mA (Sleep)
- **Uptime:** > 99% (ด้วย local buffer)

---

## Firmware Logic Overview

### Main Tasks:
1. **WiFi Manager Task:**
   - จัดการการเชื่อมต่อ WiFi
   - Auto-reconnect เมื่อสัญญาณขาดหาย
   - Fallback to AP Mode สำหรับ configuration

2. **Data Acquisition Task:**
   - จำลองข้อมูลดาวเทียม
   - กรองข้อมูลตามรัศมี 10 กม.
   - คำนวณระดับความเสี่ยง

3. **Storage Manager Task:**
   - บันทึกข้อมูลลง SD Card
   - จัดการ circular buffer
   - ลบข้อมูลเก่าอัตโนมัติ

4. **MQTT Publisher Task:**
   - เชื่อมต่อ MQTT Broker
   - Publish ข้อมูลแบบ asynchronous
   - จัดการ retry logic

5. **System Monitor Task:**
   - ตรวจสอบสถานะระบบ
   - Send heartbeat ทุก 1 นาที
   - จัดการ error และ restart

---

## Scalability & Future Enhancements

### ขยายระบบในอนาคต:
1. **Multiple Sensors:** รองรับเซนเซอร์หลายตัวในพื้นที่กว้าง
2. **Edge AI:** ใช้ ML Model สำหรับการคาดการณ์
3. **LoRaWAN Integration:** สำหรับพื้นที่ห่างไกล
4. **Real Satellite API:** เชื่อมต่อกับ NASA FIRMS API
5. **Web Dashboard:** แสดงผลแบบเรียลไทม์บน Map

---

## Reference & Resources

- [ESP32 Technical Reference](https://www.espressif.com/sites/default/files/documentation/esp32_technical_reference_manual_en.pdf)
- [MQTT Protocol Specification](https://mqtt.org/mqtt-specification/)
- [NASA FIRMS API](https://firms.modaps.eosdis.nasa.gov/)
- [PubSubClient Library](https://github.com/knolleary/pubsubclient)
- [ArduinoJson Library](https://arduinojson.org/)

---

**เอกสารนี้สร้างโดย:** IoT Solution Architect
**วันที่:** 12 ธันวาคม 2025
**เวอร์ชัน:** 1.0
