# IoT Distributed Smart Home System

A physical smart-home demonstrator with two Arduino controllers, MQTT messaging, a FastAPI and MySQL backend, and a Next.js dashboard.

![Physical smart-home model and connected devices](assets/physical-prototype.jpg)

[Watch on YouTube](https://youtu.be/fEgXwqgo7SM)

## Project Overview

The project separates device automation from central storage and visualization. Two Arduino boards handle different sensors and actuators. One serves the entry, windows, and living areas. The other serves the elevator, vehicle barrier, and basement. MQTT carries telemetry and remote commands. The backend stores timestamped events in MySQL, and the dashboard reads that history and issues control requests.

## Project Highlights

- Environmental telemetry includes temperature, pressure, light, and rain. Device and event streams include motion, NFC access, windows, lighting, door, and elevator activity.
- Two Arduino boards handle separate device I/O and local automation. A Python worker bridges their MQTT messages to typed REST endpoints.
- The dashboard polls the REST API for current readings and recent history. Remote actions travel back through MQTT.

## My Contributions

- Designed the distributed software architecture and integrated the embedded, messaging, backend, database, and dashboard layers.
- Developed the Python MQTT worker, FastAPI endpoints and data models, and MySQL persistence.
- Developed the Next.js frontend for live telemetry, historical charts, and remote actuator control.

## System Architecture

| Layer | Responsibility |
| --- | --- |
| [Arduino 1](arduino/Codigo1MQTTFinal/Codigo1MQTTFinal.ino) | Environmental readings, attic monitoring, NFC entry access, windows, door, and main-floor and attic lighting |
| [Arduino 2](arduino/Codigo2MQTTFinal/Codigo2MQTTFinal.ino) | Elevator position and call button, NFC vehicle access, barrier, and basement lighting |
| MQTT broker and worker | Device messaging, payload parsing, and posting typed measurements to the API |
| FastAPI and MySQL | Telemetry ingestion, historical queries, and publishing control requests |
| Next.js | Current readings, historical charts, and remote controls |

## Technology Stack

| Area | Technologies |
| --- | --- |
| Devices and messaging | Two Arduino controllers, WiFiS3, ArduinoMqttClient, BMP280, VL53L0X, PN532, servos, and MQTT |
| Services and storage | Python, Paho MQTT, FastAPI, Pydantic, MySQL |
| Dashboard | Next.js, React, TypeScript, Axios, Recharts |

## Technical Implementation

### Telemetry from sensors to the dashboard

1. Both controllers publish under `EQ7/HomeX/…`. The [MQTT worker](backend/mqtt_worker.py) subscribes to known telemetry topics and maps each payload to its expected string, Boolean, integer, or floating-point representation.
2. The worker issues HTTP POST requests to [FastAPI](backend/main.py). Pydantic models define the API payloads. The [repository layer](backend/repositories.py) writes records and reads measurement and event history from MySQL.
3. The [dashboard](frontend/app/page.tsx) queries REST endpoints every three seconds. It derives current values from the latest records and uses Recharts for historical plots.

### Control from the dashboard to the device

A dashboard action posts a value to a `/control/…` endpoint. FastAPI validates the requested value and publishes a command to the corresponding MQTT topic. The Arduino subscribed to that actuator topic applies the action when it receives the command. The API response reports publication intent. Device telemetry provides the observable state after control, and the software has no command acknowledgment protocol.

<table>
  <tr><th>Telemetry and dashboard</th><th>Physical system demonstration</th></tr>
  <tr>
    <td width="50%"><img src="assets/dashboard.jpg" alt="Next.js dashboard displaying measurements from the home model"></td>
    <td width="50%"><img src="assets/device-operation.jpg" alt="Devices and actuators in the smart-home demonstrator"></td>
  </tr>
</table>

## Run the Software

Start a local MQTT broker and a MySQL server with the original `casa` tables. The original SQL provisioning export is absent from this repository. [Repository queries](backend/repositories.py) define the expected table and column names. For device integration, build and configure the [two Arduino sketches](arduino/README.md). Set both boards, the API, and the MQTT worker to use the same broker. The boards need its LAN address.

Set `MYSQL_USER` and `MYSQL_PASSWORD` in the backend process environment using your local account. Optional variables are `MYSQL_HOST`, `MYSQL_PORT`, `MYSQL_DATABASE`, `MQTT_HOST`, and `MQTT_PORT`. Defaults point to local MySQL and MQTT services. The worker also accepts `SMART_HOME_API_URL`.

```sh
cd backend
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt
python -m uvicorn main:app --host 127.0.0.1 --port 8000
```

In a second terminal, use the same environment and start the worker.

```sh
cd backend
source .venv/bin/activate
python mqtt_worker.py
```

In a third terminal, run the frontend. Open `http://localhost:3000` on the same computer as the backend.

```sh
cd frontend
npm ci
npm run dev
```

## Functional Validation

The original demonstration shows measurements and device controls on the physical model. A local software check published a synthetic temperature over MQTT, verified persistence and REST readback, and observed a window command on the broker. The Next.js production build completed. The dashboard is a polling client, so the demo establishes feature behavior without quantifying delivery latency, packet loss, or availability.

## Engineering Challenges and Trade-offs

MQTT keeps device traffic independent from the REST data model. The bridge makes data types explicit before persistence. Periodic REST reads provide history and a predictable refresh interval with a simpler client. Arduino-side automation can continue independently of the dashboard. Both sketches require Wi-Fi and an initial MQTT connection at startup. Remote visibility and control depend on the broker and services being reachable.

## Limitations and Future Work

This is a local academic prototype. The API includes unauthenticated control and reset routes and belongs on an isolated development network. The repository's software can be inspected and built independently. Reproducing the original end-to-end system requires the two physical controller assemblies and the database setup. Command acknowledgment and reproducible provisioning would be useful extensions.

## Repository Guide

| Directory | Contents |
| --- | --- |
| [backend](backend/) | MQTT worker, FastAPI endpoints, DTOs, and MySQL repositories |
| [frontend](frontend/) | Next.js dashboard and REST controls |
| [arduino](arduino/) | Two firmware projects, build instructions, and public configuration templates |
| [assets](assets/) | Original prototype and dashboard imagery |

## Team and Attribution

- **Ricardo Morán Ávila** - Software architecture, MQTT-to-REST integration, FastAPI backend, MySQL persistence, Next.js dashboard, and system integration.
- **Joaquín Ruenes Hernández** - Firmware for both Arduino controllers, including sensing, MQTT communication on the devices, local automation, and actuator control.
- **Rafael Tello Arenas** - Helped build the physical smart-home structure.

The team integrated and demonstrated the full system.
