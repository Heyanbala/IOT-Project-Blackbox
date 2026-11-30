/*---------------------------------------------------------
* Project: ESP-NOW receiver
* Author: HEYAN BALASUBRAMANIAM
* Date: 2026-02-01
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
#include "secrets.h" // defines PMK_KEY and LMK_KEY (kept out of Git - see secrets_example.h)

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


