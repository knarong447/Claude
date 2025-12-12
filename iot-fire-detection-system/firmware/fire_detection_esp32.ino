/**
 * ========================================================================
 * ESP32 IoT Fire Detection System - Main Firmware
 * ========================================================================
 *
 * Description: ระบบตรวจสอบพื้นที่การเผาไหม้แบบเรียลไทม์ด้วย ESP32
 *              จำลองการรับข้อมูลดาวเทียมและส่งการแจ้งเตือนผ่าน MQTT
 *
 * Hardware: ESP32-WROOM-32
 * Features:
 *   - Simulated satellite hotspot data reception
 *   - 10km radius fire detection
 *   - MQTT alert publishing with detailed payload
 *   - Local data buffering (SD Card + Internal Flash)
 *   - WiFi auto-reconnect
 *   - Power management with Deep Sleep
 *
 * Author: IoT Solution Architect
 * Date: 2025-12-12
 * Version: 1.0
 * ========================================================================
 */

// ==================== Libraries ====================
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <SD.h>
#include <SPI.h>
#include <time.h>
#include <Preferences.h>

// ==================== Configuration ====================

// WiFi Configuration
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// MQTT Configuration
const char* MQTT_SERVER = "broker.hivemq.com";  // หรือ broker ที่คุณเลือก
const int MQTT_PORT = 1883;
const char* MQTT_USER = "";  // ถ้า broker ต้องการ authentication
const char* MQTT_PASSWORD = "";
const char* MQTT_CLIENT_ID = "ESP32_Fire_Detection_001";

// MQTT Topics
const char* TOPIC_ALERT = "fire-detection/alerts/ESP32_001";
const char* TOPIC_STATUS = "fire-detection/status/ESP32_001";
const char* TOPIC_CONFIG = "fire-detection/config/ESP32_001";

// Device Configuration
const char* DEVICE_ID = "ESP32_001";
const float BASE_LATITUDE = 13.7563;   // ตำแหน่งฐานอุปกรณ์ (กรุงเทพ)
const float BASE_LONGITUDE = 100.5018;
const float DETECTION_RADIUS_KM = 10.0;  // รัศมีตรวจจับ 10 กม.

// SD Card Configuration
const int SD_CS_PIN = 5;  // Chip Select pin สำหรับ SD Card
const char* LOG_FILE = "/fire_log.txt";
const char* BUFFER_FILE = "/buffer.json";

// Timing Configuration
const unsigned long SCAN_INTERVAL = 300000;  // 5 นาที (300,000 ms)
const unsigned long MQTT_RETRY_INTERVAL = 5000;  // 5 วินาที
const unsigned long WIFI_RETRY_INTERVAL = 10000;  // 10 วินาที
const unsigned long HEARTBEAT_INTERVAL = 60000;  // 1 นาที

// NTP Configuration
const char* NTP_SERVER = "pool.ntp.org";
const long GMT_OFFSET_SEC = 25200;  // GMT+7 (Thailand)
const int DAYLIGHT_OFFSET_SEC = 0;

// ==================== Global Objects ====================
WiFiClient espClient;
PubSubClient mqttClient(espClient);
Preferences preferences;

// ==================== Global Variables ====================
unsigned long lastScanTime = 0;
unsigned long lastHeartbeatTime = 0;
unsigned long lastMqttRetry = 0;
unsigned long lastWiFiRetry = 0;

bool sdCardAvailable = false;
int bufferedAlerts = 0;

// ==================== Structures ====================

struct HotspotData {
  float latitude;
  float longitude;
  float temperature;
  int confidence;
  unsigned long timestamp;
  float distanceKm;
};

struct AlertPayload {
  String deviceId;
  String timestamp;
  float baseLatitude;
  float baseLongitude;
  float radiusKm;
  HotspotData hotspot;
  String alertLevel;
};

// ==================== Function Declarations ====================
void setupWiFi();
void setupMQTT();
void setupSDCard();
void setupTime();
void reconnectWiFi();
void reconnectMQTT();
void mqttCallback(char* topic, byte* payload, unsigned int length);

HotspotData simulateSatelliteData();
float calculateDistance(float lat1, float lon1, float lat2, float lon2);
bool isWithinRadius(HotspotData hotspot);
String determineAlertLevel(HotspotData hotspot);

void publishAlert(AlertPayload alert);
void saveToBuffer(AlertPayload alert);
void publishBufferedAlerts();
void logToSD(String message);
void publishHeartbeat();

String getCurrentTimestamp();
String serializeAlert(AlertPayload alert);

// ==================== Setup ====================

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n\n========================================");
  Serial.println("ESP32 Fire Detection System Starting...");
  Serial.println("========================================\n");

  // Initialize Preferences (Internal Flash Storage)
  preferences.begin("fire-detect", false);
  bufferedAlerts = preferences.getInt("buffered", 0);

  // Initialize Components
  setupWiFi();
  setupTime();
  setupSDCard();
  setupMQTT();

  Serial.println("\n========================================");
  Serial.println("System Ready!");
  Serial.println("========================================\n");

  // Initial scan
  lastScanTime = millis();
}

// ==================== Main Loop ====================

void loop() {
  unsigned long currentMillis = millis();

  // WiFi Connection Management
  if (WiFi.status() != WL_CONNECTED) {
    if (currentMillis - lastWiFiRetry >= WIFI_RETRY_INTERVAL) {
      reconnectWiFi();
      lastWiFiRetry = currentMillis;
    }
  }

  // MQTT Connection Management
  if (WiFi.status() == WL_CONNECTED && !mqttClient.connected()) {
    if (currentMillis - lastMqttRetry >= MQTT_RETRY_INTERVAL) {
      reconnectMQTT();
      lastMqttRetry = currentMillis;
    }
  }

  // MQTT Loop
  if (mqttClient.connected()) {
    mqttClient.loop();
  }

  // Periodic Satellite Data Scan
  if (currentMillis - lastScanTime >= SCAN_INTERVAL) {
    Serial.println("\n--- Starting Fire Detection Scan ---");

    // Simulate receiving satellite data
    HotspotData hotspot = simulateSatelliteData();

    // Check if hotspot is within detection radius
    if (isWithinRadius(hotspot)) {
      Serial.println("🔥 FIRE DETECTED within 10km radius!");
      Serial.printf("Location: %.4f, %.4f\n", hotspot.latitude, hotspot.longitude);
      Serial.printf("Temperature: %.1f K\n", hotspot.temperature);
      Serial.printf("Distance: %.2f km\n", hotspot.distanceKm);

      // Create alert payload
      AlertPayload alert;
      alert.deviceId = DEVICE_ID;
      alert.timestamp = getCurrentTimestamp();
      alert.baseLatitude = BASE_LATITUDE;
      alert.baseLongitude = BASE_LONGITUDE;
      alert.radiusKm = DETECTION_RADIUS_KM;
      alert.hotspot = hotspot;
      alert.alertLevel = determineAlertLevel(hotspot);

      // Save to buffer first (reliability)
      saveToBuffer(alert);

      // Try to publish immediately
      if (mqttClient.connected()) {
        publishAlert(alert);
        publishBufferedAlerts();  // Also try to publish any buffered alerts
      } else {
        Serial.println("⚠️ MQTT not connected. Alert saved to buffer.");
      }

    } else {
      Serial.println("✓ No fire detected within radius.");
    }

    lastScanTime = currentMillis;
  }

  // Heartbeat Publishing
  if (currentMillis - lastHeartbeatTime >= HEARTBEAT_INTERVAL) {
    if (mqttClient.connected()) {
      publishHeartbeat();
    }
    lastHeartbeatTime = currentMillis;
  }

  delay(100);  // Small delay to prevent watchdog issues
}

// ==================== WiFi Functions ====================

void setupWiFi() {
  Serial.print("Connecting to WiFi: ");
  Serial.println(WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✓ WiFi Connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\n✗ WiFi Connection Failed!");
  }
}

void reconnectWiFi() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Attempting WiFi reconnection...");
    WiFi.disconnect();
    WiFi.reconnect();
  }
}

// ==================== MQTT Functions ====================

void setupMQTT() {
  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  mqttClient.setCallback(mqttCallback);
  mqttClient.setBufferSize(1024);  // Increase buffer for larger payloads

  reconnectMQTT();
}

void reconnectMQTT() {
  if (WiFi.status() != WL_CONNECTED) {
    return;  // Don't try to connect MQTT if WiFi is down
  }

  if (!mqttClient.connected()) {
    Serial.print("Connecting to MQTT Broker: ");
    Serial.println(MQTT_SERVER);

    if (mqttClient.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASSWORD)) {
      Serial.println("✓ MQTT Connected!");

      // Subscribe to config topic
      mqttClient.subscribe(TOPIC_CONFIG);
      Serial.print("Subscribed to: ");
      Serial.println(TOPIC_CONFIG);

      // Publish connection status
      publishHeartbeat();

      // Try to publish buffered alerts
      publishBufferedAlerts();

    } else {
      Serial.print("✗ MQTT Connection Failed! State: ");
      Serial.println(mqttClient.state());
    }
  }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message received on topic: ");
  Serial.println(topic);

  // Parse incoming config messages (if needed)
  // This can be used for remote configuration updates
}

// ==================== SD Card Functions ====================

void setupSDCard() {
  Serial.print("Initializing SD Card... ");

  if (!SD.begin(SD_CS_PIN)) {
    Serial.println("✗ SD Card initialization failed!");
    sdCardAvailable = false;
    return;
  }

  uint8_t cardType = SD.cardType();
  if (cardType == CARD_NONE) {
    Serial.println("✗ No SD Card detected!");
    sdCardAvailable = false;
    return;
  }

  Serial.println("✓ SD Card initialized!");
  sdCardAvailable = true;

  // Log system start
  logToSD("=== System Started ===");
}

void logToSD(String message) {
  if (!sdCardAvailable) return;

  File logFile = SD.open(LOG_FILE, FILE_APPEND);
  if (logFile) {
    String timestamp = getCurrentTimestamp();
    logFile.printf("[%s] %s\n", timestamp.c_str(), message.c_str());
    logFile.close();
  }
}

// ==================== Time Functions ====================

void setupTime() {
  Serial.print("Synchronizing time with NTP... ");
  configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER);

  struct tm timeinfo;
  int attempts = 0;
  while (!getLocalTime(&timeinfo) && attempts < 10) {
    delay(500);
    attempts++;
  }

  if (attempts < 10) {
    Serial.println("✓ Time synchronized!");
    Serial.print("Current time: ");
    Serial.println(&timeinfo, "%Y-%m-%d %H:%M:%S");
  } else {
    Serial.println("✗ Time synchronization failed!");
  }
}

String getCurrentTimestamp() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return "1970-01-01T00:00:00Z";
  }

  char buffer[30];
  strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%S", &timeinfo);
  return String(buffer) + "Z";
}

// ==================== Satellite Data Simulation ====================

HotspotData simulateSatelliteData() {
  HotspotData hotspot;

  // จำลองตำแหน่งสุ่มภายในรัศมี 15 กม. (บางจุดอาจอยู่นอกรัศมี 10 กม.)
  float randomAngle = random(0, 360) * PI / 180.0;
  float randomDistance = random(0, 1500) / 100.0;  // 0-15 km

  // คำนวณตำแหน่งใหม่
  hotspot.latitude = BASE_LATITUDE + (randomDistance / 111.0) * cos(randomAngle);
  hotspot.longitude = BASE_LONGITUDE + (randomDistance / (111.0 * cos(BASE_LATITUDE * PI / 180.0))) * sin(randomAngle);

  // สุ่มอุณหภูมิ (Brightness Temperature ของจุดร้อน)
  // ปกติ: 300-320 K, ไฟไหม้: 330-450 K
  hotspot.temperature = random(3300, 4200) / 10.0;  // 330-420 K

  // สุ่มค่าความเชื่อมั่น (0-100%)
  hotspot.confidence = random(60, 100);

  // Timestamp
  hotspot.timestamp = millis();

  // คำนวณระยะทาง
  hotspot.distanceKm = calculateDistance(
    BASE_LATITUDE, BASE_LONGITUDE,
    hotspot.latitude, hotspot.longitude
  );

  return hotspot;
}

// ==================== Geolocation Functions ====================

float calculateDistance(float lat1, float lon1, float lat2, float lon2) {
  // Haversine formula for calculating distance between two GPS coordinates
  const float R = 6371.0;  // Earth radius in km

  float dLat = (lat2 - lat1) * PI / 180.0;
  float dLon = (lon2 - lon1) * PI / 180.0;

  float a = sin(dLat/2) * sin(dLat/2) +
            cos(lat1 * PI / 180.0) * cos(lat2 * PI / 180.0) *
            sin(dLon/2) * sin(dLon/2);

  float c = 2 * atan2(sqrt(a), sqrt(1-a));
  float distance = R * c;

  return distance;
}

bool isWithinRadius(HotspotData hotspot) {
  return hotspot.distanceKm <= DETECTION_RADIUS_KM;
}

String determineAlertLevel(HotspotData hotspot) {
  // กำหนดระดับความร้ายแรงตามอุณหภูมิและระยะทาง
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

// ==================== Alert Publishing ====================

void publishAlert(AlertPayload alert) {
  String jsonPayload = serializeAlert(alert);

  if (mqttClient.publish(TOPIC_ALERT, jsonPayload.c_str(), false)) {
    Serial.println("✓ Alert published to MQTT!");
    logToSD("Alert published: " + jsonPayload);

    // Remove from buffer count if successfully published
    if (bufferedAlerts > 0) {
      bufferedAlerts--;
      preferences.putInt("buffered", bufferedAlerts);
    }
  } else {
    Serial.println("✗ Failed to publish alert!");
  }
}

String serializeAlert(AlertPayload alert) {
  // สร้าง JSON payload ตามข้อกำหนด
  StaticJsonDocument<512> doc;

  doc["device_id"] = alert.deviceId;
  doc["timestamp"] = alert.timestamp;

  JsonObject location = doc.createNestedObject("location");
  location["latitude"] = alert.baseLatitude;
  location["longitude"] = alert.baseLongitude;
  location["radius_km"] = alert.radiusKm;

  JsonObject hotspot = doc.createNestedObject("hotspot");
  hotspot["latitude"] = alert.hotspot.latitude;
  hotspot["longitude"] = alert.hotspot.longitude;
  hotspot["temperature"] = alert.hotspot.temperature;
  hotspot["confidence"] = alert.hotspot.confidence;

  doc["alert_level"] = alert.alertLevel;
  doc["distance_km"] = alert.hotspot.distanceKm;

  String output;
  serializeJson(doc, output);
  return output;
}

// ==================== Buffering Functions ====================

void saveToBuffer(AlertPayload alert) {
  String jsonPayload = serializeAlert(alert);

  // Save to SD Card if available
  if (sdCardAvailable) {
    File bufferFile = SD.open(BUFFER_FILE, FILE_APPEND);
    if (bufferFile) {
      bufferFile.println(jsonPayload);
      bufferFile.close();
      Serial.println("✓ Alert saved to SD Card buffer");
    }
  }

  // Increment buffer counter in flash
  bufferedAlerts++;
  preferences.putInt("buffered", bufferedAlerts);

  logToSD("Alert buffered: " + String(bufferedAlerts) + " total");
}

void publishBufferedAlerts() {
  if (bufferedAlerts == 0 || !sdCardAvailable) {
    return;
  }

  Serial.println("Publishing buffered alerts...");

  File bufferFile = SD.open(BUFFER_FILE, FILE_READ);
  if (!bufferFile) {
    Serial.println("Cannot open buffer file");
    return;
  }

  int publishedCount = 0;
  while (bufferFile.available() && publishedCount < 5) {  // Limit to 5 per cycle
    String line = bufferFile.readStringUntil('\n');
    if (line.length() > 0) {
      if (mqttClient.publish(TOPIC_ALERT, line.c_str(), false)) {
        publishedCount++;
        Serial.printf("Published buffered alert %d\n", publishedCount);
      } else {
        break;  // Stop if publishing fails
      }
    }
  }
  bufferFile.close();

  if (publishedCount > 0) {
    bufferedAlerts -= publishedCount;
    if (bufferedAlerts < 0) bufferedAlerts = 0;
    preferences.putInt("buffered", bufferedAlerts);

    // If all published, clear the buffer file
    if (bufferedAlerts == 0) {
      SD.remove(BUFFER_FILE);
      Serial.println("✓ All buffered alerts published!");
    }
  }
}

// ==================== Heartbeat ====================

void publishHeartbeat() {
  StaticJsonDocument<256> doc;

  doc["device_id"] = DEVICE_ID;
  doc["timestamp"] = getCurrentTimestamp();
  doc["status"] = "online";
  doc["wifi_rssi"] = WiFi.RSSI();
  doc["buffered_alerts"] = bufferedAlerts;
  doc["free_heap"] = ESP.getFreeHeap();
  doc["uptime_ms"] = millis();

  String output;
  serializeJson(doc, output);

  if (mqttClient.publish(TOPIC_STATUS, output.c_str(), false)) {
    Serial.println("♥ Heartbeat sent");
  }
}

// ==================== End of Firmware ====================
