/*---------------------------------------------------------
* Project: ESP-NOW receiver
* Author: HEYAN BALASUBRAMANIAM
* Date: 2026-10-15
* Description: This is a sender program for ESP-NOW communication.
* It receives data from the receiver. 
*---------------------------------------------------------*/

#include <WiFi.h>  // WiFi library
#include <esp_now.h>// ESP-NOW library

#define ESPNOW_CHANNEL 6 // channel 6 is used for the communication between the sender and the receiver. because it is a common channel that is not used by WiFi. moreover it has a good range and stability for ESP-NOW communication.

/* ========== DATA STRUCTURE ========== */
// this one ideal to send the data in a structured way. because it is easier to send and receive the data between the sender and the receiver. moreover it is used to organize the data in a structured way. so it is easier to send and receive the data between the sender and the receiver.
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

TelemetryPacket pkt; 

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

uint8_t SENDER_MAC[] = { 0x00, 0x4B, 0x12, 0xF1, 0xAF, 0x98 };   // Sender's MAC address

/* ========== ESP-NOW CALLBACK FUNCTIONS ========== */
void onReceive(const esp_now_recv_info_t *info,const uint8_t *data,
               int len) {

  if (len != sizeof(TelemetryPacket)) {
    Serial.println("Invalid packet size"); // proofcheck:if the received packet size is not equal to the size of the TelemetryPacket structure it will print "Invalid packet size" and return without processing the data.
    return;
  }

  

  memcpy(&pkt, data, sizeof(pkt)); // to copy the received data into the TelemetryPacket structure. because the data is received as a byte array. so we need to copy it into the structure to access the individual fields of the packet. moreover it is used to organize the data in a structured way. so it is easier to send and receive the data between the sender and the receiver.

  /*--------- data formate for serialploter ---------------*/

  Serial.print(pkt.roll);  Serial.print(",");
  Serial.print(pkt.pitch); Serial.print(",");
  Serial.print(pkt.yaw);   Serial.print(",");

  Serial.print(pkt.ax); Serial.print(",");
  Serial.print(pkt.ay); Serial.print(",");
  Serial.print(pkt.az); Serial.print(",");

  Serial.print(pkt.gx); Serial.print(",");
  Serial.print(pkt.gy); Serial.print(",");
  Serial.print(pkt.gz); Serial.print(",");

  Serial.print(pkt.mx); Serial.print(",");
  Serial.print(pkt.my); Serial.print(",");
  Serial.print(pkt.mz); Serial.print(",");

  Serial.print(pkt.temperature); Serial.print(",");
  Serial.println(pkt.pressure);
}

/*===============setup function===================*/
void setup() {
  Serial.begin(115200);

  /* ---- WiFi ---- */
  WiFi.mode(WIFI_STA);
  WiFi.setChannel(ESPNOW_CHANNEL);

  /* ---- ESP-NOW ---- */
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");  // proofcheck:if the ESP-NOW initialization is failed it will print "ESP-NOW init failed". and get stopped while (true); runs an infinite loop to stop the program from running further.
    while (true);
  }
  /* ---- Set Primary Master Key ---- */
    esp_now_set_pmk(PMK_KEY);

  /* ---- Add encrypted sender peer ---- */
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, SENDER_MAC, 6);
  peer.channel = ESPNOW_CHANNEL;
  peer.encrypt = true;
  memcpy(peer.lmk, LMK_KEY, 16);

  if (esp_now_add_peer(&peer) != ESP_OK) {
    Serial.println("Failed to add peer"); // proofcheck:if adding the peer fails it will print "Failed to add peer".
    while (true);
  }

  esp_now_register_recv_cb(onReceive);

  Serial.println("ESP-NOW receiver ready"); // proofcheck:if the ESP-NOW receiver is ready 
}

void loop(){}


