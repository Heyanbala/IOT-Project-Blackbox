#include <WiFi.h>
#include <esp_now.h>
#include <Wire.h>

#include <MPU9250_asukiaaa.h>
#include <Adafruit_BMP280.h>

/* ========== CONFIG ========== */

#define SDA_PIN 21
#define SCL_PIN 22
#define ESPNOW_CHANNEL 6

uint8_t MASTER_MAC[] = { 0x6C, 0xC8, 0x40, 0x34, 0xFD, 0xAC }; // CHANGE THIS

/* ========== TELEMETRY PACKET ========== */

typedef struct {
  uint32_t t_ms;
  float ax, ay, az;
  float gx, gy, gz;
  float mx, my, mz;
  float temperature;
  float pressure;
} TelemetryPacket;

/* ========== OBJECTS ========== */

MPU9250_asukiaaa mpu;
Adafruit_BMP280 bmp;
TelemetryPacket pkt;

/* ========== ESP-NOW CALLBACK ========== */

void onSend(const wifi_tx_info_t *info, esp_now_send_status_t status) {
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "TX OK" : "TX FAIL");
}

/* ========== SETUP ========== */

void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);

  // ---- IMU ----
  mpu.setWire(&Wire);
  mpu.beginAccel();
  mpu.beginGyro();
  mpu.beginMag();

  // ---- BMP280 ----
  if (!bmp.begin(0x76)) {
    Serial.println("BMP280 not detected");
    while (1);
  }

  // ---- ESP-NOW ----
  WiFi.mode(WIFI_STA);
  WiFi.setChannel(ESPNOW_CHANNEL);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    return;
  }

  esp_now_register_send_cb(onSend);

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, MASTER_MAC, 6);
  peer.channel = ESPNOW_CHANNEL;
  peer.encrypt = false;
  esp_now_add_peer(&peer);

  Serial.println("Sensor node ready");
}

/* ========== LOOP ========== */

void loop() {
  mpu.accelUpdate();
  mpu.gyroUpdate();
  mpu.magUpdate();

  pkt.t_ms = millis();

  pkt.ax = mpu.accelX();
  pkt.ay = mpu.accelY();
  pkt.az = mpu.accelZ();

  pkt.gx = mpu.gyroX();
  pkt.gy = mpu.gyroY();
  pkt.gz = mpu.gyroZ();

  pkt.mx = mpu.magX();
  pkt.my = mpu.magY();
  pkt.mz = mpu.magZ();

  pkt.temperature = bmp.readTemperature();
  pkt.pressure    = bmp.readPressure() / 100.0f; // hPa

  esp_now_send(MASTER_MAC, (uint8_t *)&pkt, sizeof(pkt));

  delay(20); // 50 Hz telemetry
}
