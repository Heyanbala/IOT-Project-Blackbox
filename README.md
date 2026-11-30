# IoT Telemetry Black Box for Industrial Drones (ESP32 + ESP-NOW)

A wireless **flight-data "black box"** for an industrial drone. An ESP32 on the drone (the **sender**) records motion and environment data during the flight – orientation (roll, pitch, yaw), raw IMU readings, temperature and pressure – and streams it over **encrypted ESP-NOW** to a second ESP32 in the lab or ground station (the **receiver**). The receiver passes the data to a PC over USB, where it can be logged, plotted in the Arduino Serial Plotter, or shown as a live **3D model** of the drone's attitude.

ESP-NOW talks directly between the two boards with no WiFi router, and in this setup gives a communication range of around **500 m**, so the drone can be monitored across a site and its flight data recovered easily.

```
        DRONE                                                    LAB / GROUND STATION
[MPU9250 + BMP280] ──I2C──> [ESP32 sender] ))) ESP-NOW, encrypted, ~500 m ))) [ESP32 receiver] ──USB──> [PC: log / Serial Plotter / 3D view]
```

## Hardware

| Part | Notes |
|---|---|
| 2 × ESP32 dev boards | sender on the drone, receiver at the ground station |
| MPU9250 | 9-axis IMU (accelerometer, gyroscope, magnetometer) |
| BMP280 | temperature and pressure, I2C address `0x76` |

**Wiring (sender):** both sensors share the I2C bus – **SDA → GPIO 21**, **SCL → GPIO 22**, plus 3.3 V and GND.

## How it works

**Sender** (`firmware/sender/sender.ino`)
1. Calibrates the gyro bias and the starting attitude (keep the board still for a few seconds after power-up).
2. Every 20 ms (50 Hz) it reads the sensors and runs a **complementary filter** (α = 0.98) that combines gyro and accelerometer data for roll and pitch.
3. Sends one packet containing raw IMU data, roll/pitch/yaw, temperature and pressure (hPa) to the receiver.

**Receiver** (`firmware/receiver/receiver.ino`)
- Accepts packets only from the known sender (encrypted peer) and prints one comma-separated line per packet:
  `roll, pitch, yaw, ax, ay, az, gx, gy, gz, mx, my, mz, temperature, pressure`

**3D viewer** (`python/cube.py`)
- Reads orientation from the receiver over serial and rotates a 3D box to match the drone's attitude in real time, using VPython.

## Setup

### 1. Libraries (Arduino IDE → Library Manager)
- `MPU9250_asukiaaa`
- `Adafruit BMP280 Library`
- ESP32 board support (Boards Manager → *esp32 by Espressif*)

### 2. MAC addresses
Each board needs to know the other's MAC address:
- In `sender.ino`, set `MASTER_MAC` to the **receiver's** MAC.
- In `receiver.ino`, set `SENDER_MAC` to the **sender's** MAC.

### 3. Encryption keys
Both sketches contain **dummy** ESP-NOW encryption keys (`PMK_KEY` and `LMK_KEY`) with comments explaining them. Before flying:
1. Replace them with your own 16 random bytes for each key.
2. Use **exactly the same** keys in `sender.ino` and `receiver.ino`.
3. Don't upload your real keys to a public repository.

### 4. Upload and run
1. Upload `receiver.ino` to one ESP32 and `sender.ino` to the other.
2. Open the receiver's Serial Monitor or Serial Plotter at **115200 baud**.

### 5. 3D viewer (optional)
```bash
cd python
pip install -r requirements.txt
python cube.py
```
Change `COM6` in `cube.py` to your receiver's serial port.

## Known limitations
- **Yaw drifts over time** – the complementary filter only corrects roll and pitch; the magnetometer is not yet used for yaw.
- A Madgwick filter was tried in an earlier version (see the commit history) – a future version could bring back full 9-axis fusion for stable yaw.

## Project history
This repository was put together from the sketch versions saved during development, one commit per version, so the history shows how the project evolved:

1. Raw IMU and BMP280 telemetry over ESP-NOW (`data3`, `mentor`)
2. Madgwick filter, sending roll/pitch/yaw (`filtordata3`, `filtormentor`)
3. Python 3D orientation viewer (`cube.py`)
4. Complementary filter with gyro calibration (`sketch_feb1a`)
5. Full telemetry packet with ESP-NOW encryption (`sketch_feb6a`, `sketch_nov3b`, `sketch_nov3a`)
