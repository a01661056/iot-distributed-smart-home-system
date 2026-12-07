# IoT Distributed Smart Home System

A physical smart-home demonstrator with Arduino sensing and actuation, MQTT messaging, a FastAPI and MySQL backend, and a Next.js dashboard.

![Physical smart-home model and connected devices](assets/physical-prototype.jpg)

[Watch on YouTube](https://youtu.be/fEgXwqgo7SM)

## Project Overview

The project separates device automation from central storage and visualization. The Arduino handles local sensors and actuators. MQTT carries telemetry and remote commands. The backend stores timestamped events in MySQL, and the dashboard reads that history and issues control requests.

## Project Highlights

- Environmental telemetry includes temperature, pressure, light, and rain. Device and event streams include motion, NFC access, windows, lighting, door, and elevator activity.
- A Python worker bridges asynchronous MQTT messages to typed REST endpoints.
- The dashboard polls the REST API for current readings and recent history. Remote actions travel back through MQTT.

## My Contributions

- Designed the distributed communication flow and integrated the MQTT, REST, MySQL, and dashboard layers.
- Developed the Python MQTT bridge, FastAPI data models and endpoints, persistence integration, and the dashboard-side telemetry and control flow.
- Coordinated end-to-end integration with the embedded subsystem. Joaquín Ruenes Hernández developed the Arduino firmware.

## System Architecture

| Layer | Responsibility |
| --- | --- |
| Arduino edge | Sensor acquisition, local automation, and actuator control |
| MQTT broker and worker | Device messaging, payload parsing, and posting typed measurements to the API |
| FastAPI and MySQL | Telemetry ingestion, historical queries, and publishing control requests |
| Next.js | Current readings, historical charts, and remote controls |

## Technology Stack

| Area | Technologies |
| --- | --- |
| Devices and messaging | Arduino, sensors and actuators, NFC, MQTT |
| Services and storage | Python, Paho MQTT, FastAPI, Pydantic, MySQL |
| Dashboard | Next.js, React, TypeScript, Axios, Recharts |

## Technical Implementation

### Telemetry from sensors to the dashboard

1. The edge device publishes under `EQ7/HomeX/…`. The [MQTT worker](backend/mqtt_worker.py) subscribes to known telemetry topics and maps each payload to its expected string, Boolean, integer, or floating-point representation.
2. The worker issues HTTP POST requests to [FastAPI](backend/main.py). Pydantic models define the API payloads. The [repository layer](backend/repositories.py) writes records and reads measurement and event history from MySQL.
3. The [dashboard](frontend/app/page.tsx) queries REST endpoints every three seconds. It derives current values from the latest records and uses Recharts for historical plots.

### Control from the dashboard to the device

A dashboard action posts a value to a `/control/…` endpoint. FastAPI validates the requested value and publishes a command to the corresponding MQTT topic. The Arduino applies the action when it receives the command. The API response reports publication intent. Device telemetry provides the observable state after control, and the software has no command acknowledgment protocol.

<table>
  <tr><th>Telemetry and dashboard</th><th>Physical system demonstration</th></tr>
  <tr>
    <td width="50%"><img src="assets/dashboard.jpg" alt="Next.js dashboard displaying measurements from the home model"></td>
    <td width="50%"><img src="assets/device-operation.jpg" alt="Devices and actuators in the smart-home demonstrator"></td>
  </tr>
</table>

## Run the Software

Start a local MQTT broker and a MySQL server with the original `casa` tables. The original SQL provisioning export is absent from this repository. [Repository queries](backend/repositories.py) define the expected table and column names. Full device integration also requires the [original Arduino firmware](arduino/README.md).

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

MQTT keeps device traffic independent from the REST data model. The bridge makes data types explicit before persistence. Periodic REST reads provide history and a predictable refresh interval with a simpler client. Arduino-side automation can continue independently of the dashboard. Remote visibility and control depend on the broker and services being reachable.

## Limitations and Future Work

This is a local academic prototype. The API includes unauthenticated control and reset routes and belongs on an isolated development network. The repository's software can be inspected and built independently. Reproducing the original end-to-end system requires the Arduino source and database setup. Command acknowledgment and reproducible provisioning would be useful extensions.

## Repository Guide

| Directory | Contents |
| --- | --- |
| [backend](backend/) | MQTT worker, FastAPI endpoints, DTOs, and MySQL repositories |
| [frontend](frontend/) | Next.js dashboard and REST controls |
| [arduino](arduino/) | Firmware attribution and availability |
| [assets](assets/) | Original prototype and dashboard imagery |

## Team and Attribution

Developed by Ricardo Morán Ávila, Joaquín Ruenes Hernández, and Rafael Tello Arenas. Ricardo Morán Ávila focused on software architecture and integration. Joaquín Ruenes Hernández developed the Arduino code. The team assembled, integrated, and demonstrated the system.
