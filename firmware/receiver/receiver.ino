#include <WiFi.h>

#include <esp_now.h>

/* ===== TELEMETRY PACKET ===== */
typedef struct {
  uint32_t t_ms;
  float ax, ay, az;
  float gx, gy, gz;
  float mx, my, mz;
  float temperature;
  float pressure;
} TelemetryPacket;

TelemetryPacket pkt;

/* ===== ESP-NOW CALLBACK ===== */
void onReceive(const esp_now_recv_info *info,
               const uint8_t *data, int len) {

  if(len != sizeof(TelemetryPacket)) return; // sanity check

  memcpy(&pkt, data, sizeof(pkt));

  // ===== SERIAL PLOTTER OUTPUT =====
  // Format: Name:Value,Name:Value,...\n
  Serial.print("AX:"); Serial.print(pkt.ax); Serial.print(",");
  Serial.print("AY:"); Serial.print(pkt.ay); Serial.print(",");
  Serial.print("AZ:"); Serial.print(pkt.az); Serial.print(",");
  Serial.print("GX:"); Serial.print(pkt.gx); Serial.print(",");
  Serial.print("GY:"); Serial.print(pkt.gy); Serial.print(",");
  Serial.print("GZ:"); Serial.print(pkt.gz); Serial.print(",");
  Serial.print("MX:"); Serial.print(pkt.mx); Serial.print(",");
  Serial.print("MY:"); Serial.print(pkt.my); Serial.print(",");
  Serial.print("MZ:"); Serial.print(pkt.mz); Serial.print(",");
  Serial.print("T:"); Serial.print(pkt.temperature); Serial.print(",");
  Serial.println("P:"); Serial.print(pkt.pressure);  // end of line
}

/* ===== SETUP ===== */
void setup() {
  Serial.begin(115200);

  WiFi.mode(WIFI_STA);
  WiFi.setChannel(6); // must match sensor

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    return;
  }

  esp_now_register_recv_cb(onReceive);

  Serial.println("Telemetry receiver ready - Serial Plotter format");
}

/* ===== LOOP ===== */
void loop() {
  // Nothing needed here, all handled in onReceive
}
