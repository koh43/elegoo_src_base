# ELEGOO Smart Robot Car V4 — Firmware

![Platform](https://img.shields.io/badge/Platform-Arduino%20Uno%20%7C%20ESP32--S3-blue)
![License](https://img.shields.io/badge/License-MIT-green)
![ROS 2](https://img.shields.io/badge/ROS%202-Jazzy-22314e?logo=ros)

Firmware for the [ELEGOO Smart Robot Car Kit V4.0](https://www.elegoo.com/blogs/arduino-projects/elegoo-smart-robot-car-kit-v4-0-tutorial): a motor/sensor controller board (Arduino Uno class) wired to an ESP32-S3 that bridges serial telemetry and a camera stream over Wi-Fi to a host computer running ROS 2.

> Unofficial community firmware, built for ROS 2 use. For the official app-focused code, see the [official repository](https://github.com/elegooofficial/ELEGOO-Smart-Robot-Car-Kit-V4.0).

## Architecture

```mermaid
flowchart LR
    A[Arduino Uno<br/>motors · IMU · ultrasonic · line trackers] -->|UART 115200| B[ESP32-S3<br/>Wi-Fi bridge + camera]
    B -->|UDP telemetry / HTTP camera| C[Host computer<br/>ROS 2]
    C -->|UDP drive commands| B -->|UART| A
    CAM[Camera OV2640] --> B
```

## Repository layout

| Directory | Contents |
|---|---|
| `mySRC_v1/` | Uno firmware: motors, MPU6050 IMU, ultrasonic, line trackers, servo, LED, IR receiver, key |
| `mySRC_wifi_cam/` | ESP32-S3 firmware: Wi-Fi, mDNS, camera HTTP server, serial ↔ UDP bridge |
| `IMU_Zero/` | Standalone bench sketch for MPU6050 offset calibration |

## Telemetry protocol

The Uno sends one line per sensor cycle (50 Hz) over UART; the ESP32 rebroadcasts each line as a UDP packet to port **9750**:

```
IMU:<ax,ay,az,gx,gy,gz>%US:<meters>%V:<volts>%LT:<l,m,r>%
```

- `IMU` — raw MPU6050 accel/gyro counts (offsets applied in firmware, see below)
- `US` — ultrasonic distance in meters; **omitted when no echo returns** (nothing in range, angled/soft surface, or sensor timeout)
- `V` — battery voltage
- `LT` — left/middle/right line tracker readings

## Command protocol

Send text lines (newline-terminated) to the Uno via the ESP32 bridge (UDP 9750, or `GET /serial_get?message=<cmd>`):

| Command | Meaning |
|---|---|
| `drive:L,R` | Combined drive. Signed speeds −255…255 per wheel (sign = direction) |
| `motor:<L\|R>,<dir>,<speed>` | Single motor. `dir` is −1/1, `speed` 0…255 |
| `servo:<angle>` | Move servo to angle 0…180 |
| `servo:<letters>` | Letter sequence: `a` left, `d` right, `r` reset |
| `imu:cal` | Run MPU6050 offset calibration (~3 min, keep the car still); offsets are saved to EEPROM |

The Uno echoes every command as `Received: <cmd>` in the telemetry stream.

## IMU calibration

- At boot, the firmware loads offsets from EEPROM (magic-checked) or falls back to built-in defaults, so the car is usable immediately.
- `imu:cal` re-runs bracket calibration, prints `IMU_CAL_DONE`, and stores the result. The next boot loads the stored values.

## Wi-Fi setup (ESP32)

1. Create `mySRC_wifi_cam/config.h` (git-ignored — never commit real credentials) defining `DEVICE_ID`, `WIFI_SSID`, and `WIFI_PASSWORD`. Example values are shown commented in `CameraServer.h`.
2. Flash the ESP32. It joins your network, starts mDNS as `<DEVICE_ID>.local`, and prints its IP address.

### ESP32 HTTP endpoints

| Endpoint | Port | Description |
|---|---|---|
| `/` | 80 | Web page (official ESP32 camera web server) |
| `/status` | 80 | Camera/sensor status JSON |
| `/capture` | 80 | Single JPEG frame |
| `/stream` | 81 | MJPEG stream |
| `/serial_get?message=<cmd>` | 80 | Send a command string to the Arduino |

Serial telemetry is broadcast on UDP port **9750**; commands sent to that port are forwarded to the Arduino.

## Building and flashing

Tested toolchains (versions matter — newer releases break this sketch):

| Board | Core | Notes |
|---|---|---|
| Uno (`mySRC_v1`) | `arduino:avr` **1.8.4** | Libraries: FastLED 3.7.8, IRremote 3.6.0, Servo 1.3.0, i2cdevlib (MPU6050/I2Cdev) |
| ESP32-S3 (`mySRC_wifi_cam`) | `esp32:esp32` **3.3.5** | Core 4.x dropped the `esp32s3eye` board definition used here |

ESP32 board settings: ESP32S3 Dev Module, PSRAM = OPI, Flash 8 MB QIO 120 MHz, USB Mode = Hardware CDC + JTAG, CDC on boot enabled, partition scheme `default_8MB`.

```bash
# Uno (CH340 USB, e.g. /dev/ttyUSB0)
arduino-cli compile --fqbn arduino:avr:uno mySRC_v1
arduino-cli upload  --fqbn arduino:avr:uno -p /dev/ttyUSB0 mySRC_v1

# ESP32-S3 (native USB, e.g. /dev/ttyACM0)
arduino-cli compile --fqbn 'esp32:esp32:esp32s3:PSRAM=opi,FlashSize=8M,FlashMode=qio120,USBMode=hwcdc,CDCOnBoot=cdc,PartitionScheme=default_8MB' mySRC_wifi_cam
arduino-cli upload  --fqbn 'esp32:esp32:esp32s3:PSRAM=opi,FlashSize=8M,FlashMode=qio120,USBMode=hwcdc,CDCOnBoot=cdc,PartitionScheme=default_8MB' -p /dev/ttyACM0 mySRC_wifi_cam
```

> ⚠️ Unplug the ESP32 from the Uno harness before flashing the Uno over USB — both share the hardware UART pins and flashing will fail or corrupt.

## Sensor status

| Component | Status |
|---|---|
| Drive motors (`drive:` / `motor:`) | ✅ |
| MPU6050 IMU + stored calibration | ✅ |
| Ultrasonic distance | ✅ (no-echo = segment omitted) |
| Battery voltage | ✅ |
| Line trackers (L/M/R independent) | ✅ |
| Servo control | ✅ |
| Status LED / key input | ✅ |
| IR remote receiver | ⚠️ Code ready; feature-gated (`USE_IR_RM_CTRL`) |
| ESP32 camera + Wi-Fi bridge | ✅ |

## Companion repositories

- [`elegoo_src_ros2`](https://github.com/koh43/elegoo_src_ros2) — ROS 2 nodes that publish this telemetry and accept `cmd_vel`
- [`elegoo_src_ros2_interfaces`](https://github.com/koh43/elegoo_src_ros2_interfaces) — custom messages (`Ultrasonic`, `Voltage`, `LineTracker`)
- [`elegoo_src_ros2_ws`](https://github.com/koh43/elegoo_src_ros2_ws) — Docker workspace

## License

MIT — see [LICENSE](LICENSE).
