/*---------------------------------------------------------
* Project: ESP-NOW sender
* Author: https://github.com/takaxing/M5StickC_ESP_NOW
* Date: 2026-02-01
* Description: This is a sender program for ESP-NOW communication.
* It sends data to the receiver. 
*---------------------------------------------------------*/


#include <esp_now.h> // ESP-NOW library
#include <WiFi.h> // WiFi library
#include <MPU9250_asukiaaa.h> // MPU9250 library
#include <Adafruit_BMP280.h> // BMP280 library
#include <Wire.h> // Wire library

/* ========== CONFIG ========== */

#define SDA_PIN 21
#define SCL_PIN 22
#define ESPNOW_CHANNEL 6

uint8_t MASTER_MAC[] = { 0x6C, 0xC8, 0x40, 0x34, 0xFD, 0xAC };  // Receiver's MAC address

/* ========== DATA STRUCTURE ========== */
typedef struct {
  uint32_t t_ms;

  // Raw IMU data (acceleration, gyro, magnetometer)
  float ax, ay, az; // acceleration
  float gx, gy, gz; // gyro
  float mx, my, mz; // magnetometer

  // Orientation (roll, pitch, yaw) 
  float roll, pitch, yaw;

  // Environmental data (temperature  , pressure)
  float temperature;
  float pressure;
} TelemetryPacket ;

/* ========== VARIABLES ========== */
MPU9250_asukiaaa mpu; // MPU9250 object is created
Adafruit_BMP280 bmp;
TelemetryPacket pkt;

/* ===== Gyro angles ===== */
float gyroAngleX = 0.0f;
float gyroAngleY = 0.0f;
float gyroAngleZ = 0.0f;

/* ===== Roll, pitch, yaw ===== */
float roll = 0.0f;
float pitch = 0.0f;
float yaw = 0.0f;

/* ===== Gyro bias ===== */
float gxBias = 0.0f;
float gyBias = 0.0f;
float gzBias = 0.0f;

unsigned long lastMicros = 0;
const float alpha = 0.98f;

/* ========== ESP-NOW CALLBACK FUNCTIONS ========== */
void onSend(const wifi_tx_info_t *info, esp_now_send_status_t status) {
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "TX OK" : "TX FAIL"); // proofcheck:if the data is sent successfull it will print "TX OK" otherwise it will print "TX FAIL".
}

/* ========== CALIBRATION FUNCTIONS ========== */
void calibrateGyro() {
  const int samples = 500;
  gxBias = gyBias = gzBias = 0;  // Initialize biases to 0
  // TO FIND THE AVERAGE OF THE GYRO READINGS.
  for (int i = 0; i < samples; i++) {
    mpu.gyroUpdate();
    gxBias += mpu.gyroX();  
    gyBias += mpu.gyroY();
    gzBias += mpu.gyroZ();
    delay(5);  
  } 
  gxBias /= samples;  // Calculate average
  gyBias /= samples;
  gzBias /= samples;
}

/* ========== ALIGNMENT FUNCTIONS ========== */
void alignInitialAttitude() {
  const int samples = 500;  
  float ax = 0, ay = 0, az = 0;  // Initialize acceleration values to 0

  for (int i = 0; i < samples; i++) {
    mpu.accelUpdate(); // to get the acceleration values.
    ax += mpu.accelX();
    ay += mpu.accelY();
    az += mpu.accelZ();
    delay(5);
  }

  ax /= samples;  // Calculate average
  ay /= samples;
  az /= samples;

  float norm = sqrt(ax*ax + ay*ay + az*az); // to normalize the acceleration values because it is not 1g.
  ax /= norm;
  ay /= norm;
  az /= norm;

  gyroAngleX = atan2(ay, az) * RAD_TO_DEG;  // roll angle
  gyroAngleY = atan2(-ax, sqrt(ay*ay + az*az)) * RAD_TO_DEG;  // pitch angle
  gyroAngleZ = 0.0f; //their is no yaw angle in this case.because it is a 2D IMU, moreover yor basd on gravity.
}

/* ========== SETUP FUNCTION ========== */

void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN); // i2c 
  Wire.setClock(400000);

  mpu.setWire(&Wire); // MPU9250  
  mpu.beginAccel();
  mpu.beginGyro();
  mpu.beginMag();

  if (!bmp.begin(0x76)) { // BMP280
    Serial.println("BMP280 not detected");
    while (1);
  }

  delay(2000); // need to wait for the sensor to settle. then we can start the calibration.

  calibrateGyro();
  alignInitialAttitude();

  WiFi.mode(WIFI_STA); // set the ESP32 as a station.
  WiFi.setChannel(ESPNOW_CHANNEL); // set the channel for the ESP-NOW communication.

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed"); // proofcheck:if the ESP-NOW initialization is failed it will print "ESP-NOW init failed". and get stopped.
    return;
  }

  esp_now_register_send_cb(onSend);  

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, MASTER_MAC, 6);
  peer.channel = ESPNOW_CHANNEL;
  peer.encrypt = false;
  esp_now_add_peer(&peer);

  lastMicros = micros();
  Serial.println("Sensor node ready");
}

/* ========== LOOP FUNCTION ========== */
void loop() {
  /* ---- Time ---- */
  unsigned long now = micros();
  float dt = (now - lastMicros) * 1e-6f;
  lastMicros = now;

  /* ---- Update sensors ---- */
  mpu.accelUpdate();
  mpu.gyroUpdate();
  mpu.magUpdate();

  float ax = mpu.accelX();
  float ay = mpu.accelY();
  float az = mpu.accelZ();

  float gx = mpu.gyroX() - gxBias;
  float gy = mpu.gyroY() - gyBias;
  float gz = mpu.gyroZ() - gzBias;

  /* ---- Normalize accel ---- */
  float norm = sqrt(ax*ax + ay*ay + az*az);
  ax /= norm;
  ay /= norm;
  az /= norm;

  /* ---- Accel angles ---- */
  float accRoll  = atan2(ay, az) * RAD_TO_DEG;
  float accPitch = atan2(-ax, sqrt(ay*ay + az*az)) * RAD_TO_DEG;

  /* ---- Integrate gyro ---- */
  gyroAngleX += gx * dt;
  gyroAngleY += gy * dt;
  gyroAngleZ += gz * dt;

  /* ---- Complementary filter ---- */
  gyroAngleX = alpha * gyroAngleX + (1.0f - alpha) * accRoll;
  gyroAngleY = alpha * gyroAngleY + (1.0f - alpha) * accPitch;

  roll  = gyroAngleX;
  pitch = gyroAngleY;
  yaw   = gyroAngleZ;

  /* ---- Fill telemetry ---- */
  pkt.t_ms = millis();

  pkt.ax = mpu.accelX();
  pkt.ay = mpu.accelY();
  pkt.az = mpu.accelZ();

  pkt.gx = gx;
  pkt.gy = gy;
  pkt.gz = gz;

  pkt.mx = mpu.magX();
  pkt.my = mpu.magY();
  pkt.mz = mpu.magZ();

  pkt.roll  = roll;
  pkt.pitch = pitch;
  pkt.yaw   = yaw;

  pkt.temperature = bmp.readTemperature();
  pkt.pressure    = bmp.readPressure() / 100.0f;

  esp_now_send(MASTER_MAC, (uint8_t *)&pkt, sizeof(pkt));

  delay(20); // 50 Hz telemetry
}

