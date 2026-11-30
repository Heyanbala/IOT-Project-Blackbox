# ESP32 IMU Telemetry over ESP-NOW

Wireless motion and environment sensing with two ESP32 boards. The **sender** reads an MPU9250 IMU and a BMP280 sensor, works out its orientation (roll, pitch, yaw), and sends everything to the **receiver** over **encrypted ESP-NOW** – no WiFi router needed. The receiver prints the data over USB, where it can be viewed in the Arduino Serial Plotter or as a live **3D model** with the Python viewer.

```
[MPU9250 + BMP280] ──I2C──> [ESP32 sender] ))) ESP-NOW (encrypted) ))) [ESP32 receiver] ──USB──> [PC: Serial Plotter / cube.py]
```

## Hardware

| Part | Notes |
|---|---|
| 2 × ESP32 dev boards | one sender, one receiver |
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
- Reads orientation from the receiver over serial and rotates a 3D box to match the sender board, using VPython.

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
The ESP-NOW encryption keys are kept out of Git. In **both** `firmware/sender/` and `firmware/receiver/`:
1. Copy `secrets_example.h` to `secrets.h`.
2. Fill in your 16-byte `PMK_KEY` and `LMK_KEY` – they must be **identical** on both boards.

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

> ⚠️ **Note:** `cube.py` expects lines like `ROLL:x,PITCH:y,YAW:z` (the format from an earlier receiver version). The current receiver prints plain comma-separated values, so the viewer needs a small update to read them.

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
