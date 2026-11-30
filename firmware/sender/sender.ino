/*---------------------------------------------------------
* Project: ESP-NOW sender
* Author: HEYAN BALASUBRAMANIAM
* Date: 2026-10-12
* Description: This is a sender program for ESP-NOW communication.
* It sends data to the receiver. 
---->peer.encrypt = false; // this line need to checkin the end.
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
MPU9250_asukiaaa mpu;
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
/* ========== ENCRYPTION KEYS ========== */
// ⚠️ DUMMY KEYS – for demonstration only. Replace them with your own before using this project.
//
// ESP-NOW encryption uses AES-128, so each key is 16 bytes (128 bits), written as 16 hex values.
//  - PMK (Primary Master Key): set once with esp_now_set_pmk(). It is used to encrypt the LMK.
//  - LMK (Local Master Key):   set per peer in peer.lmk. It encrypts the actual data packets
//                              sent between this sender and the receiver.
// Without encryption, anyone nearby with an ESP32 could read the drone's telemetry.
// With it, only a board that has the same keys can decrypt the data.
//
// How to set your own keys:
//  1. Make up 16 random bytes for each key (e.g. use a random hex generator).
//  2. Use EXACTLY the same PMK and LMK in both sender.ino and receiver.ino,
//     otherwise the receiver will not be able to read the packets.
//  3. Do not upload your real keys to a public repository.
uint8_t PMK_KEY[16] = {
  0x01,0x02,0x03,0x04,
  0x05,0x06,0x07,0x08,
  0x09,0x0A,0x0B,0x0C,
  0x0D,0x0E,0x0F,0x10
};

uint8_t LMK_KEY[16] = {
  0x11,0x12,0x13,0x14,
  0x15,0x16,0x17,0x18,
  0x19,0x1A,0x1B,0x1C,
  0x1D,0x1E,0x1F,0x20
};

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
  /* ---- Set Primary Master Key ---- */
esp_now_set_pmk(PMK_KEY);
Serial.println("ESP-NOW initialized successfully"); // proofcheck:if the ESP-NOW is initialized successfully it will print "ESP-NOW initialized successfully".

  esp_now_register_send_cb(onSend);  

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, MASTER_MAC, 6);// channel 6 is used for the communication between the sender and the receiver. because it is a common channel that is not used by WiFi. moreover it has a good range and stability for ESP-NOW communication.
  peer.channel = ESPNOW_CHANNEL;
  peer.encrypt = true; // encryption is not used in this example for eacy of understanding. but i will try it later.
  memcpy(peer.lmk, LMK_KEY, 16); // to set the LMK key for the peer.
  esp_now_add_peer(&peer);

  lastMicros = micros();
  Serial.println("Sensor node ready"); // proofcheck: if the sensor node is ready.
}

/* ========== LOOP FUNCTION ========== */
void loop() {
  /* ---- Time ---- */
  unsigned long now = micros();
  float dt = (now - lastMicros) * 1e-6f;
  lastMicros = now;

  /* ---- Update sensors ---- */
  // to update the sensor readings. because the MPU9250 library does not have a function to read all the sensors at once. so we need to call the update function for each sensor separately.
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
  // to normalize the acceleration values because it is not 1g. moreover it is used to calculate the roll and pitch angles while calibrating the initial attitude. because the roll and pitch angles are calculated based on the gravity vector. so we need to normalize the acceleration values to get the correct angles.
  float norm = sqrt(ax*ax + ay*ay + az*az);
  ax /= norm;
  ay /= norm;
  az /= norm;

  /* ---- Accel angles ---- */
  // to calculate the roll and pitch angles based on the acceleration values. because the roll and pitch angles are calculated based on the gravity vector. so we can use the acceleration values to calculate the angles. moreover it is used in the complementary filter to fuse the gyro and accel data together.
  float accRoll  = atan2(ay, az) * RAD_TO_DEG;
  float accPitch = atan2(-ax, sqrt(ay*ay + az*az)) * RAD_TO_DEG;

  /* ---- Integrate gyro ---- */
  // to integrate the gyro readings to get the angles. because the gyro readings are in degrees per second. so we need to multiply it by the time step to get the angles in degrees. moreover it is used in the complementary filter to fuse the gyro and accel data together.
  gyroAngleX += gx * dt;
  gyroAngleY += gy * dt;
  gyroAngleZ += gz * dt;

  /* ---- Complementary filter ---- */
  // to fuse the gyro and accel data together. because the gyro data is good for short-term measurements but it drifts over time. while the accel data is good for long-term measurements but it is noisy. so we can use a complementary filter to combine the strengths of both sensors. moreover it is used to get a more stable and accurate estimation of the roll and pitch angles.
  // but tis one alos not perfect because it is a simple complementary filter. it does not take into account the magnetometer data for yaw estimation. so the yaw angle will drift over time. moreover it does not use a more advanced sensor fusion algorithm like a Kalman filter or a Madgwick filter. so the angles may not be very accurate. but it is good enough for demonstration purposes.
  // I need to chect later on the more advanced sensor fusion algorithms to get a better estimation of the angles. moreover i will try to use the magnetometer data to get a better estimation of the yaw angle. because the magnetometer data can be used to correct the yaw drift caused by the gyro. so it can improve the overall accuracy of the orientation estimation.
  gyroAngleX = alpha * gyroAngleX + (1.0f - alpha) * accRoll;
  gyroAngleY = alpha * gyroAngleY + (1.0f - alpha) * accPitch;

  roll  = gyroAngleX;
  pitch = gyroAngleY;
  yaw   = gyroAngleZ;

  /* ---- Fill telemetry ---- */
  // to fill the telemetry packet with the sensor data. because we need to send the sensor data to the receiver. so we need to fill the telemetry packet with the data before sending it. moreover it is used to organize the data in a structured way. so it is easier to send and receive the data between the sender and the receiver.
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

