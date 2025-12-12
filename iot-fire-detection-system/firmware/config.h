/**
 * ========================================================================
 * ESP32 Fire Detection System - Configuration Header
 * ========================================================================
 *
 * คำแนะนำในการใช้งาน:
 * 1. คัดลอกไฟล์นี้เป็น config.h
 * 2. แก้ไขค่าต่างๆ ตามสภาพแวดล้อมของคุณ
 * 3. อัปโหลดไปยัง ESP32
 *
 * ========================================================================
 */

#ifndef CONFIG_H
#define CONFIG_H

// ==================== WiFi Configuration ====================
#define WIFI_SSID "YOUR_WIFI_SSID"              // ชื่อ WiFi Network ของคุณ
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"      // รหัสผ่าน WiFi

// ==================== MQTT Broker Configuration ====================
// ตัวอย่าง Public MQTT Brokers:
// - broker.hivemq.com (Port 1883)
// - test.mosquitto.org (Port 1883)
// - broker.emqx.io (Port 1883)

#define MQTT_SERVER "broker.hivemq.com"         // MQTT Broker address
#define MQTT_PORT 1883                          // MQTT Port (1883 for non-TLS)
#define MQTT_USER ""                            // MQTT Username (ถ้ามี)
#define MQTT_PASSWORD ""                        // MQTT Password (ถ้ามี)
#define MQTT_CLIENT_ID "ESP32_Fire_Detection_001"  // Client ID (ต้องไม่ซ้ำกัน)

// ==================== Device Location Configuration ====================
// ตั้งค่าตำแหน่งที่ติดตั้งอุปกรณ์
// ตัวอย่าง: กรุงเทพมหานคร
#define BASE_LATITUDE 13.7563                   // Latitude ของตำแหน่งฐาน
#define BASE_LONGITUDE 100.5018                 // Longitude ของตำแหน่งฐาน
#define DETECTION_RADIUS_KM 10.0                // รัศมีการตรวจจับ (กิโลเมตร)

// ==================== Device Identification ====================
#define DEVICE_ID "ESP32_001"                   // Device ID (เปลี่ยนสำหรับแต่ละอุปกรณ์)

// ==================== MQTT Topics Configuration ====================
#define TOPIC_ALERT "fire-detection/alerts/ESP32_001"
#define TOPIC_STATUS "fire-detection/status/ESP32_001"
#define TOPIC_CONFIG "fire-detection/config/ESP32_001"
#define TOPIC_LOG "fire-detection/logs/ESP32_001"

// ==================== Hardware Pin Configuration ====================
#define SD_CS_PIN 5                             // SD Card Chip Select Pin
#define LED_STATUS_PIN 2                        // Status LED Pin (ถ้ามี)
#define BUZZER_PIN 4                            // Buzzer Pin (ถ้ามี)

// ==================== Timing Configuration ====================
#define SCAN_INTERVAL_MS 300000                 // ช่วงเวลาสแกน (5 นาที = 300,000 ms)
#define HEARTBEAT_INTERVAL_MS 60000             // ส่ง Heartbeat ทุก 1 นาที
#define WIFI_RETRY_INTERVAL_MS 10000            // ลอง reconnect WiFi ทุก 10 วินาที
#define MQTT_RETRY_INTERVAL_MS 5000             // ลอง reconnect MQTT ทุก 5 วินาที

// ==================== NTP Time Configuration ====================
#define NTP_SERVER "pool.ntp.org"               // NTP Server
#define GMT_OFFSET_SEC 25200                    // GMT+7 (Thailand) = 7*3600
#define DAYLIGHT_OFFSET_SEC 0                   // ไม่มี Daylight Saving

// ==================== Data Storage Configuration ====================
#define LOG_FILE_PATH "/fire_log.txt"           // Path สำหรับ Log File
#define BUFFER_FILE_PATH "/buffer.json"         // Path สำหรับ Buffer File
#define MAX_LOG_SIZE_KB 500                     // ขนาดสูงสุดของ Log File (KB)

// ==================== Alert Configuration ====================
// กำหนดเกณฑ์สำหรับระดับการแจ้งเตือน
#define TEMP_CRITICAL 400.0                     // อุณหภูมิระดับ Critical (Kelvin)
#define TEMP_HIGH 370.0                         // อุณหภูมิระดับ High
#define TEMP_MEDIUM 340.0                       // อุณหภูมิระดับ Medium
#define DIST_CRITICAL_KM 3.0                    // ระยะทางระดับ Critical (km)
#define DIST_HIGH_KM 5.0                        // ระยะทางระดับ High (km)
#define MIN_CONFIDENCE 60                       // ค่าความเชื่อมั่นขั้นต่ำ (%)

// ==================== Simulation Configuration ====================
#define SIM_MAX_DISTANCE_KM 15.0                // ระยะสูงสุดสำหรับจำลองข้อมูล
#define SIM_TEMP_MIN 330.0                      // อุณหภูมิขั้นต่ำ (Kelvin)
#define SIM_TEMP_MAX 420.0                      // อุณหภูมิสูงสุด (Kelvin)
#define SIM_CONFIDENCE_MIN 60                   // ความเชื่อมั่นขั้นต่ำ (%)
#define SIM_CONFIDENCE_MAX 100                  // ความเชื่อมั่นสูงสุด (%)

// ==================== Power Management ====================
#define ENABLE_DEEP_SLEEP false                 // เปิดใช้ Deep Sleep Mode
#define DEEP_SLEEP_DURATION_SEC 300             // ระยะเวลา Deep Sleep (วินาที)
#define LOW_BATTERY_THRESHOLD 20                // Battery threshold สำหรับ Deep Sleep (%)

// ==================== Debug Configuration ====================
#define DEBUG_MODE true                         // เปิด/ปิด Debug messages
#define SERIAL_BAUD_RATE 115200                 // Serial baud rate

// ==================== Advanced Configuration ====================
#define MQTT_BUFFER_SIZE 1024                   // ขนาด buffer สำหรับ MQTT messages
#define MAX_BUFFERED_ALERTS 100                 // จำนวนสูงสุดของ alerts ที่บัฟเฟอร์
#define MQTT_KEEPALIVE_SEC 60                   // MQTT Keepalive interval
#define MQTT_QOS 1                              // MQTT QoS Level (0, 1, or 2)

// ==================== Security Configuration ====================
// สำหรับใช้กับ MQTT over TLS (Port 8883)
#define USE_MQTT_TLS false                      // เปิดใช้ TLS (ต้องมี certificate)
#define MQTT_TLS_PORT 8883                      // MQTT TLS Port

// Root CA Certificate (ตัวอย่าง - ต้องแทนที่ด้วยของจริง)
const char* ROOT_CA_CERT = R"EOF(
-----BEGIN CERTIFICATE-----
YOUR_ROOT_CA_CERTIFICATE_HERE
-----END CERTIFICATE-----
)EOF";

#endif // CONFIG_H
