# แผนภาพการไหลของข้อมูล (Data Flow Diagram)
## IoT Fire Detection System

---

## 1. System Level Data Flow

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                         IoT Fire Detection System                           │
│                        รัศมีตรวจจับ 10 กิโลเมตร                             │
└─────────────────────────────────────────────────────────────────────────────┘

    ┌──────────────────┐
    │   Satellite      │
    │   Data Source    │
    │   (Simulated)    │
    └────────┬─────────┘
             │
             │ Hotspot Data
             │ (Every 5 min)
             │
             ▼
    ┌─────────────────────────────┐
    │      ESP32 Device           │
    │                             │
    │  ┌───────────────────────┐  │
    │  │  Data Acquisition     │  │
    │  │  - Receive Data       │  │
    │  │  - Parse Coordinates  │  │
    │  │  - Extract Temp       │  │
    │  └──────────┬────────────┘  │
    │             │                │
    │             ▼                │
    │  ┌───────────────────────┐  │
    │  │  Data Processing      │  │
    │  │  - Calculate Distance │  │
    │  │  - Filter 10km Radius │  │
    │  │  - Determine Level    │  │
    │  └──────────┬────────────┘  │
    │             │                │
    │             ▼                │
    │        ┌────────┐            │
    │        │ Fire?  │            │
    │        └───┬─┬──┘            │
    │            │ │               │
    │       No   │ │ Yes           │
    │            │ │               │
    │            │ └───────────────┼──────┐
    │            │                 │      │
    │            │                 ▼      ▼
    │            │    ┌──────────────────────────┐
    │            │    │   Local Storage          │
    │            │    │   ┌──────────────────┐   │
    │            │    │   │   SD Card        │   │
    │            │    │   │   - buffer.json  │   │
    │            │    │   │   - fire_log.txt │   │
    │            │    │   └──────────────────┘   │
    │            │    │   ┌──────────────────┐   │
    │            │    │   │ Internal Flash   │   │
    │            │    │   │ - Alert Counter  │   │
    │            │    │   │ - Preferences    │   │
    │            │    │   └──────────────────┘   │
    │            │    └─────────┬────────────────┘
    │            │              │
    │            │              │
    │            ▼              ▼
    │  ┌───────────────────────────┐
    │  │  MQTT Publisher           │
    │  │  - Connect Broker         │
    │  │  - Publish Alert          │
    │  │  - QoS 1                  │
    │  └──────────┬────────────────┘
    │             │                │
    └─────────────┼────────────────┘
                  │
                  │ MQTT Protocol
                  │ (WiFi)
                  │
                  ▼
    ┌──────────────────────────────┐
    │      MQTT Broker             │
    │   (broker.hivemq.com)        │
    │                              │
    │   Topics:                    │
    │   - fire-detection/alerts    │
    │   - fire-detection/status    │
    │   - fire-detection/config    │
    └──────────┬───────────────────┘
               │
               │ MQTT Subscribe
               │
     ┌─────────┴──────────┬──────────────┐
     │                    │              │
     ▼                    ▼              ▼
┌─────────────┐    ┌────────────┐  ┌──────────────┐
│ Web         │    │ Mobile     │  │ Monitoring   │
│ Dashboard   │    │ App        │  │ System       │
│             │    │            │  │              │
│ - Real-time │    │ - Push     │  │ - Analytics  │
│   Map       │    │   Notif    │  │ - Logging    │
│ - Alerts    │    │ - History  │  │ - Reports    │
└─────────────┘    └────────────┘  └──────────────┘
```

---

## 2. Detailed ESP32 Firmware Flow

```
┌─────────────────────────────────────────────────────────────────────────┐
│                     ESP32 Main Loop Flow                                │
└─────────────────────────────────────────────────────────────────────────┘

     START
       │
       ▼
  ┌────────────────┐
  │  System Setup  │
  │                │
  │  1. Serial     │
  │  2. WiFi       │
  │  3. NTP Time   │
  │  4. SD Card    │
  │  5. MQTT       │
  └───────┬────────┘
          │
          ▼
  ┌───────────────────┐
  │   Main Loop       │
  │   (Continuous)    │
  └───────┬───────────┘
          │
          │
    ┌─────┴─────┐
    │           │
    ▼           ▼
┌─────────┐  ┌─────────────┐
│ Check   │  │ Check       │
│ WiFi    │  │ MQTT        │
│ Status  │  │ Status      │
└────┬────┘  └─────┬───────┘
     │             │
     │ Not         │ Not
     │ Connected   │ Connected
     ▼             ▼
┌────────────┐ ┌──────────────┐
│ Reconnect  │ │ Reconnect    │
│ WiFi       │ │ MQTT         │
└────┬───────┘ └──────┬───────┘
     │                │
     │                │
     └────────┬───────┘
              │
              ▼
    ┌─────────────────────┐
    │ Timer Check:        │
    │ Scan Interval?      │
    │ (5 minutes)         │
    └──────────┬──────────┘
               │
          Yes  │  No → Continue Loop
               │
               ▼
    ┌──────────────────────────┐
    │ Simulate Satellite Data  │
    │                          │
    │ Generate:                │
    │ - Random Lat/Lon         │
    │ - Random Temp (330-420K) │
    │ - Random Confidence      │
    │ - Calculate Distance     │
    └──────────┬───────────────┘
               │
               ▼
    ┌────────────────────────┐
    │ Calculate Distance     │
    │ from Base Location     │
    │                        │
    │ Using Haversine        │
    │ Formula                │
    └──────────┬─────────────┘
               │
               ▼
        ┌──────────────┐
        │  Distance    │
        │  <= 10 km?   │
        └──┬────────┬──┘
           │        │
       Yes │        │ No
           │        │
           │        └───────────────┐
           │                        │
           ▼                        │
┌──────────────────────┐            │
│ Determine Alert Level│            │
│                      │            │
│ Critical: >400K & <3km│           │
│ High: >370K or <5km  │            │
│ Medium: >340K        │            │
│ Low: Others          │            │
└──────────┬───────────┘            │
           │                        │
           ▼                        │
┌──────────────────────┐            │
│ Create JSON Payload  │            │
│                      │            │
│ {                    │            │
│   device_id,         │            │
│   timestamp,         │            │
│   location {..},     │            │
│   hotspot {..},      │            │
│   alert_level,       │            │
│   distance_km        │            │
│ }                    │            │
└──────────┬───────────┘            │
           │                        │
           ▼                        │
┌─────────────────────────┐         │
│ Save to Local Buffer    │         │
│                         │         │
│ 1. Append to SD Card    │         │
│    (/buffer.json)       │         │
│                         │         │
│ 2. Increment Counter    │         │
│    in Flash Memory      │         │
│                         │         │
│ 3. Write to Log File    │         │
└──────────┬──────────────┘         │
           │                        │
           ▼                        │
    ┌───────────────┐               │
    │  MQTT         │               │
    │  Connected?   │               │
    └───┬───────┬───┘               │
        │       │                   │
    Yes │       │ No                │
        │       │                   │
        │       └──────────┐        │
        │                  │        │
        ▼                  ▼        │
┌───────────────┐  ┌──────────────┐ │
│ Publish Alert │  │ Keep in      │ │
│ to MQTT       │  │ Buffer       │ │
│               │  │              │ │
│ Topic:        │  │ Retry Later  │ │
│ fire-detection│  └──────────────┘ │
│ /alerts/      │                   │
│ ESP32_001     │                   │
└───────┬───────┘                   │
        │                           │
        ▼                           │
┌───────────────────┐               │
│ Publish Success?  │               │
└───┬───────────┬───┘               │
    │           │                   │
Yes │           │ No                │
    │           │                   │
    │           └──────────┐        │
    │                      │        │
    ▼                      ▼        │
┌──────────────┐  ┌────────────────┐│
│ Clear Buffer │  │ Keep in Buffer ││
│ Entry        │  │                ││
│              │  │ Will Retry on  ││
│ Decrement    │  │ Next Cycle     ││
│ Counter      │  └────────────────┘│
└──────┬───────┘                    │
       │                            │
       ▼                            │
┌──────────────────────┐            │
│ Try Publish Buffered │            │
│ Alerts (if any)      │            │
│                      │            │
│ Max 5 per cycle      │            │
└──────────┬───────────┘            │
           │                        │
           │                        │
           │◄───────────────────────┘
           │
           ▼
    ┌──────────────────┐
    │ Timer Check:     │
    │ Heartbeat?       │
    │ (1 minute)       │
    └──────┬───────────┘
           │
      Yes  │  No → Continue Loop
           │
           ▼
    ┌──────────────────────┐
    │ Publish Heartbeat    │
    │                      │
    │ Status Info:         │
    │ - Device ID          │
    │ - Timestamp          │
    │ - WiFi RSSI          │
    │ - Buffered Alerts    │
    │ - Free Heap          │
    │ - Uptime             │
    └──────────┬───────────┘
               │
               ▼
         Continue Loop
         (delay 100ms)
```

---

## 3. MQTT Communication Flow

```
┌─────────────────────────────────────────────────────────────────┐
│                    MQTT Communication Layer                     │
└─────────────────────────────────────────────────────────────────┘

ESP32                          MQTT Broker                    Clients
  │                                 │                            │
  │ 1. CONNECT                     │                            │
  ├────────────────────────────────>│                            │
  │    Client ID: ESP32_001        │                            │
  │    Keep Alive: 60s             │                            │
  │                                 │                            │
  │ 2. CONNACK                      │                            │
  │<────────────────────────────────┤                            │
  │    Connection Accepted          │                            │
  │                                 │                            │
  │ 3. SUBSCRIBE                    │                            │
  ├────────────────────────────────>│                            │
  │    Topic: fire-detection/       │                            │
  │           config/ESP32_001      │                            │
  │    QoS: 1                       │                            │
  │                                 │                            │
  │ 4. SUBACK                       │                            │
  │<────────────────────────────────┤                            │
  │                                 │                            │
  │ 5. PUBLISH (Alert)              │                            │
  ├────────────────────────────────>│                            │
  │    Topic: fire-detection/       │                            │
  │           alerts/ESP32_001      │                            │
  │    QoS: 1                       │                            │
  │    Payload: {JSON Alert Data}   │                            │
  │                                 │                            │
  │                                 │ 6. Forward to Subscribers  │
  │                                 ├───────────────────────────>│
  │                                 │                            │
  │ 7. PUBACK                       │                            │
  │<────────────────────────────────┤                            │
  │                                 │                            │
  │ 8. PUBLISH (Heartbeat)          │                            │
  ├────────────────────────────────>│                            │
  │    Topic: fire-detection/       │                            │
  │           status/ESP32_001      │                            │
  │    QoS: 0 (Fire and Forget)    │                            │
  │                                 │                            │
  │                                 │ 9. Forward to Subscribers  │
  │                                 ├───────────────────────────>│
  │                                 │                            │
  │ ...Keep Alive (every 60s)...    │                            │
  │                                 │                            │
  │ 10. PINGREQ                     │                            │
  ├────────────────────────────────>│                            │
  │                                 │                            │
  │ 11. PINGRESP                    │                            │
  │<────────────────────────────────┤                            │
  │                                 │                            │
```

---

## 4. Data Storage Flow

```
┌─────────────────────────────────────────────────────────────────┐
│                    Local Storage Management                     │
└─────────────────────────────────────────────────────────────────┘

Fire Detected
      │
      ▼
┌──────────────────┐
│ Create Alert     │
│ JSON Payload     │
└────────┬─────────┘
         │
         ├──────────────────────────┬──────────────────────────┐
         │                          │                          │
         ▼                          ▼                          ▼
┌─────────────────┐      ┌──────────────────┐      ┌──────────────────┐
│ SD Card         │      │ Internal Flash   │      │ Serial Output    │
│                 │      │  (Preferences)   │      │  (Debug)         │
│ Write to:       │      │                  │      │                  │
│ /buffer.json    │      │ Key: "buffered"  │      │ Print Alert      │
│                 │      │ Value: Counter   │      │ Details          │
│ Mode: APPEND    │      │                  │      │                  │
└────────┬────────┘      └────────┬─────────┘      └──────────────────┘
         │                        │
         │                        │
         ▼                        ▼
┌─────────────────┐      ┌──────────────────┐
│ Also write to:  │      │ Increment:       │
│ /fire_log.txt   │      │ bufferedAlerts++ │
│                 │      │                  │
│ Format:         │      │ Save to NVS      │
│ [Timestamp]     │      │ Memory           │
│ Alert info      │      │                  │
└─────────────────┘      └──────────────────┘
         │
         │
         ▼
┌──────────────────────────┐
│ Check File Size          │
│                          │
│ If > 500 KB:             │
│ - Rotate log file        │
│ - Keep last 10 MB        │
│ - Delete oldest entries  │
└──────────────────────────┘


Publishing Flow:
───────────────

MQTT Connected
      │
      ▼
┌──────────────────────┐
│ Read from:           │
│ /buffer.json         │
│                      │
│ Read line by line    │
│ (Max 5 per cycle)    │
└────────┬─────────────┘
         │
         ▼
┌──────────────────────┐
│ Publish to MQTT      │
│                      │
│ QoS 1 (Acknowledged) │
└────┬───────────┬─────┘
     │           │
Success│           │Failed
     │           │
     ▼           ▼
┌─────────┐  ┌──────────┐
│ Remove  │  │ Keep in  │
│ from    │  │ Buffer   │
│ Buffer  │  │          │
│         │  │ Retry    │
│ Counter-│  │ Later    │
└─────────┘  └──────────┘
     │
     ▼
All Published?
     │
    Yes
     │
     ▼
┌──────────────────┐
│ Delete           │
│ /buffer.json     │
│                  │
│ Reset Counter    │
│ to 0             │
└──────────────────┘
```

---

## 5. Error Handling Flow

```
┌─────────────────────────────────────────────────────────────────┐
│                    Error Handling & Recovery                    │
└─────────────────────────────────────────────────────────────────┘

Error Occurred
      │
      ▼
┌──────────────┐
│ Identify     │
│ Error Type   │
└──────┬───────┘
       │
       ├─────────────┬────────────┬────────────┬─────────────┐
       │             │            │            │             │
       ▼             ▼            ▼            ▼             ▼
┌────────────┐ ┌──────────┐ ┌──────────┐ ┌────────────┐ ┌──────────┐
│ WiFi       │ │ MQTT     │ │ SD Card  │ │ Memory     │ │ Other    │
│ Failed     │ │ Failed   │ │ Failed   │ │ Full       │ │ Errors   │
└─────┬──────┘ └────┬─────┘ └────┬─────┘ └─────┬──────┘ └────┬─────┘
      │             │            │             │             │
      ▼             ▼            ▼             ▼             ▼
┌────────────┐ ┌──────────┐ ┌──────────┐ ┌────────────┐ ┌──────────┐
│ Retry      │ │ Retry    │ │ Use      │ │ Free up    │ │ Log      │
│ Connect    │ │ Connect  │ │ Flash    │ │ Memory     │ │ Error    │
│            │ │          │ │ Memory   │ │            │ │          │
│ Max 10     │ │ Max 5    │ │ Instead  │ │ Clear old  │ │ Continue │
│ attempts   │ │ attempts │ │          │ │ logs       │ │          │
│            │ │          │ │ Continue │ │            │ │          │
│ Wait 10s   │ │ Wait 5s  │ │          │ │ Restart    │ │          │
└─────┬──────┘ └────┬─────┘ └────┬─────┘ └─────┬──────┘ └────┬─────┘
      │             │            │             │             │
      │             │            │             │             │
      └─────────────┴────────────┴─────────────┴─────────────┘
                                 │
                                 ▼
                        ┌─────────────────┐
                        │ Continue        │
                        │ Operation       │
                        │                 │
                        │ System Remains  │
                        │ Operational     │
                        └─────────────────┘
```

---

## 6. Complete System Interaction

```
┌────────────────────────────────────────────────────────────────────────┐
│                     Complete System Overview                           │
└────────────────────────────────────────────────────────────────────────┘

External World           ESP32 Device            Cloud Services
─────────────            ────────────            ──────────────

                    ┌─────────────────────┐
                    │                     │
[Satellite Data] ──>│  Data Simulator     │
(Simulated)         │                     │
                    └──────────┬──────────┘
                               │
                               ▼
                    ┌─────────────────────┐
                    │  Distance Filter    │
                    │  (10 km radius)     │
                    └──────────┬──────────┘
                               │
                        ┌──────┴──────┐
                        │             │
                   Fire │             │ No Fire
                        │             │
                        ▼             ▼
                ┌──────────────┐  ┌─────────┐
                │ Alert Logic  │  │ Log     │
                └──────┬───────┘  │ Only    │
                       │          └─────────┘
                       ▼
            ┌──────────────────────┐
            │  Local Storage       │
            │  ┌────────────────┐  │
            │  │ SD Card        │  │
            │  └────────────────┘  │
            │  ┌────────────────┐  │
            │  │ Flash Memory   │  │
            │  └────────────────┘  │
            └──────────┬───────────┘
                       │
                       ▼
            ┌──────────────────────┐
            │  WiFi Module         │
            └──────────┬───────────┘
                       │
                       │ MQTT
                       │ Protocol
                       │
[Internet] <───────────┘
    │
    │
    ▼
┌─────────────────────┐
│  MQTT Broker        │
│  (Cloud/Local)      │
└─────────┬───────────┘
          │
          │ Distribute
          │
    ┌─────┴─────┬──────────┬──────────┐
    │           │          │          │
    ▼           ▼          ▼          ▼
┌────────┐ ┌────────┐ ┌────────┐ ┌────────┐
│ Web    │ │ Mobile │ │ Email  │ │ Other  │
│ App    │ │ App    │ │ Alert  │ │ Systems│
└────────┘ └────────┘ └────────┘ └────────┘

[Users]    [Users]    [Users]    [Auto
                                  Systems]
```

---

**สร้างโดย:** IoT Solution Architect Team
**วันที่:** 12 ธันวาคม 2025
**เอกสารเวอร์ชัน:** 1.0
