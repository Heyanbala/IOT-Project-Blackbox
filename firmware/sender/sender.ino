#include <WiFi.h>
#include <esp_now.h>
#include <Wire.h>

#include <MPU9250_asukiaaa.h>
#include <Adafruit_BMP280.h>
#include <MadgwickAHRS.h>

/* ========== CONFIG ========== */
#define SDA_PIN 21
#define SCL_PIN 22
#define ESPNOW_CHANNEL 6

uint8_t MASTER_MAC[] = { 0x6C, 0xC8, 0x40, 0x34, 0xFD, 0xAC }; // CHANGE if needed

/* ========== TELEMETRY PACKET ========== */
typedef struct {
  uint32_t t_ms;
  float roll;
  float pitch;
  float yaw;
  float temperature;
  float pressure;
} TelemetryPacket;

/* ========== OBJECTS ========== */
MPU9250_asukiaaa mpu;
Adafruit_BMP280 bmp;
Madgwick filter;

TelemetryPacket pkt;

/* ========== ESP-NOW CALLBACK ========== */
void onSend(const wifi_tx_info_t *info, esp_now_send_status_t status) {
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "TX OK" : "TX FAIL");
}

/* ========== SETUP ========== */
void setup() {
  Serial.begin(115200);

  // I2C
  Wire.begin(SDA_PIN, SCL_PIN);

  // MPU9250
  mpu.setWire(&Wire);
  mpu.beginAccel();
  mpu.beginGyro();
  mpu.beginMag();

  // BMP280
  if (!bmp.begin(0x76)) {
    Serial.println("BMP280 not detected");
    while (1);
  }

  // Madgwick filter
  filter.begin(50); // 50 Hz update rate

  // ESP-NOW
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

  Serial.println("SLAVE ready (Madgwick enabled)");
}

/* ========== LOOP ========== */
void loop() {
  // Update sensors
  mpu.accelUpdate();
  mpu.gyroUpdate();
  mpu.magUpdate();

  // Read values
  float ax = mpu.accelX();
  float ay = mpu.accelY();
  float az = mpu.accelZ();

  // Gyro → radians/sec
  float gx = mpu.gyroX() * DEG_TO_RAD;
  float gy = mpu.gyroY() * DEG_TO_RAD;
  float gz = mpu.gyroZ() * DEG_TO_RAD;

  float mx = mpu.magX();
  float my = mpu.magY();
  float mz = mpu.magZ();

  // Madgwick update
  filter.update(gx, gy, gz, ax, ay, az, mx, my, mz);

  // Fill packet
  pkt.t_ms = millis();
  pkt.roll  = filter.getRoll();
  pkt.pitch = filter.getPitch();
  pkt.yaw   = filter.getYaw();

  pkt.temperature = bmp.readTemperature();
  pkt.pressure    = bmp.readPressure() / 100.0f; // hPa

  // Send packet
  esp_now_send(MASTER_MAC, (uint8_t *)&pkt, sizeof(pkt));

  delay(20); // 50 Hz
}
