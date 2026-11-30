from vpython import *
import serial
import math

# ----- SERIAL -----
ser = serial.Serial('COM6', 115200, timeout=1)

# ----- 3D OBJECT -----
scene.title = "ESP32 IMU Orientation"
scene.forward = vector(-1, -1, -1)

cube = box(length=1, height=0.2, width=0.5, color=color.blue)

# Reference axes
x_axis = vector(1, 0, 0)
y_axis = vector(0, 1, 0)
z_axis = vector(0, 0, 1)

while True:
    try:
        line = ser.readline().decode().strip()
        if not line:
            continue

        # Receiver sends: roll,pitch,yaw,ax,ay,az,...
        # (older receivers sent ROLL:x,PITCH:y,YAW:z - both formats work)
        parts = line.split(",")
        if len(parts) < 3:
            continue  # skip start-up messages like "ESP-NOW receiver ready"

        roll  = float(parts[0].split(":")[-1])
        pitch = float(parts[1].split(":")[-1])
        yaw   = float(parts[2].split(":")[-1])

        # Convert to radians
        roll  = math.radians(roll)
        pitch = math.radians(pitch)
        yaw   = math.radians(yaw)

        # Reset orientation
        cube.axis = vector(1, 0, 0)
        cube.up   = vector(0, 1, 0)

        # Apply rotations (Z → Y → X)
        cube.rotate(angle=yaw,   axis=z_axis)
        cube.rotate(angle=pitch, axis=y_axis)
        cube.rotate(angle=roll,  axis=x_axis)

    except ValueError:
        continue  # ignore lines that aren't numbers (e.g. "Invalid packet size")
    except Exception as e:
        print("Error:", e)
