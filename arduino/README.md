# Arduino Edge Firmware

Joaquín Ruenes Hernández developed both sketches used in the smart-home demonstration. The two boards run separate firmware and share the same MQTT broker.

| Sketch | Sensors and local behavior | Actuators and remote commands |
| --- | --- | --- |
| [`Codigo1MQTTFinal`](Codigo1MQTTFinal/Codigo1MQTTFinal.ino) | BMP280 temperature and pressure, ambient light, rain, attic monitoring, and PN532 entry access | Three windows, two lighting channels, and the entry door. OLED and buzzer provide local feedback. |
| [`Codigo2MQTTFinal`](Codigo2MQTTFinal/Codigo2MQTTFinal.ino) | VL53L0X elevator position, elevator call button, and PN532 vehicle access | Elevator, vehicle barrier, and basement light. The barrier is controlled locally. |

The boards publish their own telemetry under `EQ7/HomeX/…` and subscribe to separate actuator topics under `EQ7/HomeX/control/…`. The FastAPI backend and MQTT worker must use the same broker as the boards.

## Build and Configure

1. Install the Arduino UNO R4 Boards core. The build target is **Arduino UNO R4 WiFi** (`arduino:renesas_uno:unor4wifi`). Open each sketch in its own directory.
2. Install ArduinoMqttClient, Servo, Adafruit_VL53L0X, and Adafruit PN532 for both sketches. Also install Adafruit GFX Library, Adafruit SSD1306, Adafruit Unified Sensor, and Adafruit BMP280 Library for the first sketch. Install any dependencies prompted by Library Manager. Wire and WiFiS3 come from the board core.
3. For each board, copy `LocalConfig.example.h` to `LocalConfig.h`. Set the Wi-Fi network, broker LAN address, and MQTT port. Use the local broker configured for the backend. The example leaves these values blank and authorizes zero NFC cards.
4. If testing NFC, configure the authorized four-byte card IDs and corresponding MQTT strings locally, then set `allowedUIDsCount`. The entry sketch also expects one display name per allowed card, after the reserved entry at index zero. Git ignores the local configuration.

From the repository root, compile the sketches separately.

```sh
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi arduino/Codigo1MQTTFinal
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi arduino/Codigo2MQTTFinal
```

Both public sketches compile with the Arduino UNO R4 Boards core 1.6.0. The build does not exercise sensors, actuators, or MQTT on physical boards.
