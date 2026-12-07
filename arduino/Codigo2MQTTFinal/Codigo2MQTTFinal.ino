#include <Wire.h>
#include <Servo.h>
#include <Adafruit_VL53L0X.h>
#include <Adafruit_PN532.h>   // NFC
#include <WiFiS3.h>
#include <ArduinoMqttClient.h>

#if __has_include("LocalConfig.h")
#include "LocalConfig.h"
#else
#include "LocalConfig.example.h"
#endif

WiFiClient wifiClient;
MqttClient mqttClient(wifiClient);

//Publish Topics
const char pubTopicFocoSotano[] = "EQ7/HomeX/foco_sotano";
const char pubTopicBotonElev[] = "EQ7/HomeX/boton_elevador";
const char pubTopicElevador[] = "EQ7/HomeX/elevador";
const char pubTopicNfcCoche[] = "EQ7/HomeX/nfc_coche";

//Suscription topics
const char susTopicFocoSotano[] = "EQ7/HomeX/control/foco_sotano";
const char susTopicElevador[] = "EQ7/HomeX/control/elevador";

// Variables globales MQTT
uint8_t basementLight = 2;
uint8_t elevatorIsUp = 0; //
unsigned long lastMsg = 0;

uint8_t callElevator = 0;
uint8_t focoSotanoOn = 0;


// Recepcion de mensaje MQTT
void mqttMessage(int messageSize) {
  String topic = mqttClient.messageTopic();
  String payload = mqttClient.readString();
  int valor = payload.toInt();

  Serial.print("[MQTT] ");
  Serial.print(topic);
  Serial.print(" -> ");
  Serial.println(payload);

  // Foco Sótano 0/1
  if (topic == susTopicFocoSotano) {
    if(valor == 0){
      basementLight = 0;
      mqttClient.beginMessage(pubTopicFocoSotano);
      mqttClient.print(0);
      mqttClient.endMessage();
    }else if(valor == 1){
      basementLight = 1;
      mqttClient.beginMessage(pubTopicFocoSotano);
      mqttClient.print(1);
      mqttClient.endMessage();
    }else{
      basementLight = 2;
    }
    return;
  }

  // Elevador (recibe 1)
  if (topic == susTopicElevador) {
    if(valor == 1){
      callElevator = 1;
    }else if(valor == 2){
      callElevator = 2;
    }else{
      callElevator = 0;
    }
    return;
  }

}

// NFC
#define PN532_IRQ   2
#define PN532_RESET 3

#define allowedUIDSize   4
Adafruit_PN532 nfc(PN532_IRQ, PN532_RESET);

// Elevador
Servo servo;
int currentState = 1500;
bool elevatorUp = false;
uint8_t state = 0;

Adafruit_VL53L0X lox = Adafruit_VL53L0X();
float distance;

Servo pluma;

#define buttonPin 7

#define focoSotanoPin 8
bool focoIsOn = false;
unsigned long focoOffTime = 0; // Momento en que debe apagarse
const unsigned long FOCO_ON_TIME = 10000; // 10 segundos

// NFC
bool giveAccess(uint8_t* currentUID, int size) {
  for (int j = 0; j < allowedUIDsCount; j++) {
    bool match = true;
    for (int i = 0; i < size; i++) {
      if (currentUID[i] != allowedUIDs[j][i]) {
        match = false;
        break;
      }
    }
    if (match) {
      mqttClient.beginMessage(pubTopicNfcCoche);
      mqttClient.print(allowedUIDsString[j]);
      mqttClient.endMessage();
      return true;
    }
  }
  return false;
}

// Movimientos elevador
void subirElevador() {
  unsigned long inicio = millis();
  Serial.println("subirElevador() INICIO");
  while (distance > 157 && distance < 1000) {
    servo.writeMicroseconds(1700);   // subir
    VL53L0X_RangingMeasurementData_t measure;
    lox.rangingTest(&measure, false);
    distance = measure.RangeMilliMeter;

    Serial.print("Distancia subiendo: ");
    Serial.println(distance);

    // Para evitar que se cuelgue si algo sale mal
    if (millis() - inicio > 6000) {
      Serial.println("TIMEOUT subiendo elevador");
      break;
    }
  }
  servo.writeMicroseconds(1500);     // stop
  Serial.println("subirElevador() FIN");
  elevatorIsUp = 1;
  mqttClient.beginMessage(pubTopicElevador);
  mqttClient.print(elevatorIsUp);
  mqttClient.endMessage();
}

void bajarElevador() {
  digitalWrite(focoSotanoPin, HIGH); //encender foco
  focoIsOn = true;
  focoOffTime = millis() + FOCO_ON_TIME;
  mqttClient.beginMessage(pubTopicFocoSotano);
  mqttClient.print(1);
  mqttClient.endMessage();
  unsigned long inicio = millis();
  Serial.println("bajarElevador() INICIO");
  while (distance < 235) {
    servo.writeMicroseconds(1300);   // bajar
    VL53L0X_RangingMeasurementData_t measure;
    lox.rangingTest(&measure, false);
    distance = measure.RangeMilliMeter;

    Serial.print("Distancia bajando: ");
    Serial.println(distance);

    if (millis() - inicio > 6000) {
      Serial.println("TIMEOUT bajando elevador");
      break;
    }
  }
  servo.writeMicroseconds(1500);     // stop
  Serial.println("bajarElevador() FIN");
  elevatorIsUp = 0;
  mqttClient.beginMessage(pubTopicElevador);
  mqttClient.print(elevatorIsUp);
  mqttClient.endMessage();
}

void esperarYSubir() {

  Serial.println("Esperando a que el VL53L0X detecte algo...");

  unsigned long timeout = millis() + 15000;  // Máximo 15 segundos para detectar

  while (millis() < timeout) {
    VL53L0X_RangingMeasurementData_t measure;
    lox.rangingTest(&measure, false);
    distance = measure.RangeMilliMeter;

    Serial.print("Distancia esperando: ");
    Serial.println(distance);

    if (distance < 235) {
      Serial.println("Objeto detectado en el elevador");
      delay(2000);
      subirElevador();
      pluma.write(0);
      delay(6000);
      pluma.write(90);
      break;
    }
    delay(200);
  }


  delay(1500);

}


void setup() {
  Serial.begin(9600);
  while (!Serial) { }   // en algunas placas es necesario

  Serial.println("Inicio setup");

  pinMode(focoSotanoPin, OUTPUT);

  servo.attach(6);
  pluma.attach(5);

  Wire.begin();

  Serial.println("Antes de lox.begin()");
  if (!lox.begin()) {
    Serial.println("ERROR: No se encontro el VL53L0X");
    while (1);
  }
  Serial.println("VL53L0X listo");

  // Medición inicial de distancia
  VL53L0X_RangingMeasurementData_t measure;
  lox.rangingTest(&measure, false);
  distance = measure.RangeMilliMeter;
  Serial.print("Distancia inicial: ");
  Serial.println(distance);

  //NFC
  Serial.println("Antes de nfc.begin()");
  nfc.begin();
  Serial.println("Despues de nfc.begin()");

  uint32_t versiondata = nfc.getFirmwareVersion();
  if (!versiondata) {
    Serial.println("PN532 no encontrado :(");
    while (1) { }
  }
  nfc.SAMConfig();
  Serial.println("NFC listo");

  // Boton
  pinMode(buttonPin, INPUT_PULLUP);

  pluma.write(90);

  // Connect to WiFi
  if (ssid[0] == '\0' || broker[0] == '\0') {
    Serial.println("Configure Wi-Fi and MQTT in LocalConfig.h.");
    while (true) { delay(1000); }
  }
  Serial.println("Attempting to connect to Wi-Fi.");
  while (WiFi.begin(ssid, pass) != WL_CONNECTED) {
    // failed, retry
    Serial.print(".");
    delay(5000);
  }

  Serial.println("You're connected to the network");
  Serial.println();

  // Connect MQTT
  Serial.println("Attempting to connect to the MQTT broker.");

  if (!mqttClient.connect(broker, port)) {
    Serial.print("MQTT connection failed! Error code = ");
    Serial.println(mqttClient.connectError());
    while (1);
  }

  Serial.println("You're connected to the MQTT broker!");

  mqttClient.onMessage(mqttMessage);

  mqttClient.subscribe(susTopicFocoSotano);
  mqttClient.subscribe(susTopicElevador);

  subirElevador();
  elevatorUp = true;

}

void loop() {

  mqttClient.poll();  // Para no perder la comunicacion con el broker

/*
  int msg = mqttClient.parseMessage(); // Esperar mensaje
  if (msg) {
    mqttMessage();
  }
  */

  if(basementLight == 1){
    digitalWrite(focoSotanoPin, HIGH); //encender foco
    focoIsOn = true;
  }else if(basementLight == 0){
    digitalWrite(focoSotanoPin, LOW); //apagar foco
    focoIsOn = false;
  }

  // Leer botón
  state = digitalRead(buttonPin);
  if (state == LOW || callElevator == 1) {
    callElevator = 0;
    Serial.println("Boton presionado -> bajar elevador");
    mqttClient.beginMessage(pubTopicBotonElev);
    mqttClient.print(1);
    mqttClient.endMessage();
    bajarElevador();
  }

  if(callElevator == 2){
    callElevator = 0;
    subirElevador();
    pluma.write(0);
    delay(6000);
    pluma.write(90);
  }

  if (focoIsOn && millis() >= focoOffTime && basementLight != 1 && basementLight != 0)  {
    digitalWrite(focoSotanoPin, LOW);    // Cerrar puerta
    focoIsOn = false;
    Serial.println("Foco apagado automáticamente");
    mqttClient.beginMessage(pubTopicFocoSotano);
    mqttClient.print(0);
    mqttClient.endMessage();
  }

  // NFC y puerta
  uint8_t uid[7];
  uint8_t uidLength;

  // Timeout corto para que NO bloquee el loop si no hay tarjeta
  if (nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLength, 50)) {
    Serial.print("Tarjeta detectada. UID length = ");
    Serial.println(uidLength);

    if (uidLength == allowedUIDSize && giveAccess(uid, uidLength)) {
      unsigned long start = millis();
      Serial.println("ACCESO CONCEDIDO -> subir elevador");
      subirElevador();
      pluma.write(0);
      delay(6000);
      pluma.write(90);
      bajarElevador();
    } else {
      Serial.println("ACCESO DENEGADO");
    }
  }

  delay(50);
}
