#include <WiFi.h>
#include <esp_now.h>

/* ===== TELEMETRY PACKET (MUST MATCH SLAVE) ===== */
typedef struct {
  uint32_t t_ms;
  float roll;
  float pitch;
  float yaw;
  float temperature;
  float pressure;
} TelemetryPacket;

TelemetryPacket pkt;

/* ===== ESP-NOW RECEIVE CALLBACK ===== */
void onReceive(const esp_now_recv_info *info,
               const uint8_t *data, int len) {

  if (len != sizeof(TelemetryPacket)) return;

  memcpy(&pkt, data, sizeof(pkt));

  // ===== SERIAL PLOTTER FORMAT =====
  Serial.print("ROLL:");  Serial.print(pkt.roll);  Serial.print(",");
  Serial.print("PITCH:"); Serial.print(pkt.pitch); Serial.print(",");
  Serial.print("YAW:");   Serial.print(pkt.yaw);   Serial.print(",");
  Serial.print("TEMP:");  Serial.print(pkt.temperature); Serial.print(",");
  Serial.println("PRES:"); Serial.print(pkt.pressure);
}

/* ===== SETUP ===== */
void setup() {
  Serial.begin(115200);

  WiFi.mode(WIFI_STA);
  WiFi.setChannel(6);  // MUST match slave channel

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    return;
  }

  esp_now_register_recv_cb(onReceive);

  Serial.println("MASTER ready (Telemetry Receiver)");
}

/* ===== LOOP ===== */
void loop() {
  // Nothing here – ESP-NOW callback handles everything
}
