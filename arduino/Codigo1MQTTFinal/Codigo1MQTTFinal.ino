#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h> // Display (no lo usas todavía, pero está bien incluido)
#include <Adafruit_VL53L0X.h> // Distancia (igual, por si luego lo usas)
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>  // Temperatura y presión
#include <Servo.h>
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
const char pubTopicTemperatura[] = "EQ7/HomeX/temperatura";
const char pubTopicPresion[] = "EQ7/HomeX/presion";
const char pubTopicLuz[] = "EQ7/HomeX/luz";
const char pubTopicLluvia[] = "EQ7/HomeX/lluvia";
const char pubTopicPuerta[] = "EQ7/HomeX/puerta";
const char pubTopicMovAtico[] = "EQ7/HomeX/movimiento_atico";
const char pubTopicVentana1[] = "EQ7/HomeX/ventana1";
const char pubTopicVentana2[] = "EQ7/HomeX/ventana2";
const char pubTopicVentana3[] = "EQ7/HomeX/ventana3";
const char pubTopicFocoAtico[] = "EQ7/HomeX/foco_atico";
const char pubTopicFocoPb[] = "EQ7/HomeX/foco_pb";
const char pubTopicNfcPuerta[] = "EQ7/HomeX/nfc_puerta";

//Suscription topics
const char susTopicVentana1[] = "EQ7/HomeX/control/ventana1";
const char susTopicVentana2[] = "EQ7/HomeX/control/ventana2";
const char susTopicVentana3[] = "EQ7/HomeX/control/ventana3";
const char susTopicFocoAtico[] = "EQ7/HomeX/control/foco_atico";
const char susTopicFocoPb[] = "EQ7/HomeX/control/foco_pb";
const char susTopicPuerta[] = "EQ7/HomeX/control/puerta";

//Variables globales MQTT
uint8_t aticMovement = 0;

uint8_t ventana1 = 0; //Atico1
uint8_t openVentanaAtico1 = 2;

uint8_t ventana2 = 0; //Atico2
uint8_t openVentanaAtico2 = 2;

uint8_t ventana3 = 0; //Pb
uint8_t openVentanaPb = 2;

uint8_t aticLight = 0;
uint8_t aticLightOn = 2;

float pbLight = 0;
uint8_t pbLightOn = 2;

uint8_t rainInt = 0;

uint8_t doorOpen = 0;
uint8_t openDoor = 0;

unsigned long lastMsg = 0;

unsigned long lastSensorRead = 0;

bool firstPublish = false;

// Recepcion de mensaje MQTT
void mqttMessage(int messageSize) {
  String topic = mqttClient.messageTopic();
  String payload = mqttClient.readString();
  int valor = payload.toInt();

  Serial.print("[MQTT] ");
  Serial.print(topic);
  Serial.print(" -> ");
  Serial.println(payload);

  // Ventanas
  if (topic == susTopicVentana1) {
    if (valor == 0){
      openVentanaAtico1 = 0;
    }else if(valor == 1){
      openVentanaAtico1 = 1;
    }else{
      openVentanaAtico1 = 2;
    }
    return;
  }

  if (topic == susTopicVentana2) {
    if (valor == 0){
      openVentanaAtico2 = 0;
    }else if(valor == 1){
      openVentanaAtico2 = 1;
    }else{
      openVentanaAtico2 = 2;
    }
    return;
  }

  if (topic == susTopicVentana3) {
    if (valor == 0){
      openVentanaPb = 0;
    }else if(valor == 1){
      openVentanaPb = 1;
    }else{
      openVentanaPb = 2;
    }
    return;
  }

  // Foco Ático (0/1)
  if (topic == susTopicFocoAtico) {
    if (valor == 0){
      aticLightOn = 0;
      aticLight = 0;
      mqttClient.beginMessage(pubTopicFocoAtico);
      mqttClient.print(aticLight);
      mqttClient.endMessage();
    }else if(valor == 1){
      aticLightOn = 1;
      aticLight = 1;
      mqttClient.beginMessage(pubTopicFocoAtico);
      mqttClient.print(aticLight);
      mqttClient.endMessage();
    }else{
      aticLightOn = 2;
    }
    return;
  }

  // Foco Pb
  if (topic == susTopicFocoPb) {
    if (valor == 0){
      pbLightOn = 0;
    }else if(valor == 1){
      pbLightOn = 1;
    }else{
      pbLightOn = 2;
    }
    return;
  }


  // Puerta
  if (topic == susTopicPuerta) {
    if (valor == 1){
      openDoor = 1;
    }else{
      openDoor = 0;
    }
    return;
  }

}

// NFC
#define PN532_IRQ   7
#define PN532_RESET 4

#define allowedUIDSize   4
uint8_t UIDentered = 0;

Adafruit_PN532 nfc(PN532_IRQ, PN532_RESET);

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
      UIDentered = j+1;
      mqttClient.beginMessage(pubTopicNfcPuerta);
      mqttClient.print(allowedUIDsString[j]);
      mqttClient.endMessage();
      return true;
    }
  }
  mqttClient.beginMessage(pubTopicNfcPuerta);
  mqttClient.print(0);
  mqttClient.endMessage();
  return false;
}

// Servos
Servo puerta;
#define puertaPin 6

Servo ventanaPb;
#define ventanaPbPin 10

Servo ventanaAtico1;
#define ventanaAtico1Pin 5

Servo ventanaAtico2;
#define ventanaAtico2Pin 11

// Constantes puerta
const int PUERTA_CERRADA = 90;
const int PUERTA_ABIERTA = 0;

// BMP
Adafruit_BMP280 bmp;
#define BMP_ADDRESS 0x76

// Distancia
Adafruit_VL53L0X lox = Adafruit_VL53L0X();

//Focos
#define focoAticoPin 2
#define focoPbPin 3

//Sensor de luz
#define lightSensor A2

// Variables globales
float temperature = 0;
float lastTemp = 0;
float pressure = 0;
float lastPress = 0;
float distance = 0;
float percentageLight = 0.0;
int pwmValue;


// Control no bloqueante de puerta
bool doorIsOpen = false;
unsigned long doorCloseTime = 0; // Momento en que debe cerrarse
const unsigned long DOOR_OPEN_TIME = 6000; // 6 segundos

// Control no bloqueante de luz atico
bool focoIsOn = false;
unsigned long focoOffTime = 0; // Momento en que debe cerrarse
const unsigned long FOCO_ON_TIME = 6000; // 6 segundos

// Buzzer
#define buzzerPin 9

// Melodía acceso concedido (3 notas)
const int goodMelodyFreqs[]    = {1200, 1500, 2000};
const int goodMelodyDurations[] = {120, 120, 200};   // en ms
const int goodMelodyLength = 3;

// Melodía acceso denegado (2 notas)
const int badMelodyFreqs[]     = {800, 600};
const int badMelodyDurations[] = {200, 300};         // en ms
const int badMelodyLength = 2;

// Estado del buzzer (no bloqueante)
bool buzzerPlaying = false;
const int* currentMelodyFreqs = nullptr;
const int* currentMelodyDurations = nullptr;
int currentMelodyLength = 0;
int currentNoteIndex = 0;
unsigned long noteEndTime = 0;

void startMelody(const int* freqs, const int* durations, int length) {
  currentMelodyFreqs = freqs;
  currentMelodyDurations = durations;
  currentMelodyLength = length;
  currentNoteIndex = 0;
  buzzerPlaying = true;

  // Iniciar primera nota
  tone(buzzerPin, currentMelodyFreqs[currentNoteIndex], currentMelodyDurations[currentNoteIndex]);
  noteEndTime = millis() + currentMelodyDurations[currentNoteIndex];
}

void startGoodMelody() {
  startMelody(goodMelodyFreqs, goodMelodyDurations, goodMelodyLength);
}

void startBadMelody() {
  startMelody(badMelodyFreqs, badMelodyDurations, badMelodyLength);
}

void updateBuzzer() {
  if (!buzzerPlaying) return;

  if (millis() >= noteEndTime) {
    currentNoteIndex++;
    if (currentNoteIndex >= currentMelodyLength) {
      // Ya acabó la melodía
      noTone(buzzerPin);
      buzzerPlaying = false;
    } else {
      // Siguiente nota
      tone(buzzerPin, currentMelodyFreqs[currentNoteIndex], currentMelodyDurations[currentNoteIndex]);
      noteEndTime = millis() + currentMelodyDurations[currentNoteIndex];
    }
  }
}

//OLED
Adafruit_SSD1306 display(128,64, &Wire, -1);
bool OledIsOn = false;
unsigned long OledOffTime = 0;        // Momento en que debe apagarse
const unsigned long OLED_ON_TIME = 6000; // 6 segundos

#define rainSensorPin 8
int rain;

void setup() {
  Serial.begin(9600);
  Wire.begin();
  Wire.setTimeout(50);
  Wire.setClock(100000);
  analogReadResolution(14);

  // BMP
  if (!bmp.begin(BMP_ADDRESS)) {
    Serial.println("No se encontró BMP280 :(");
    // while (1);
  }

  // NFC
  nfc.begin();
  uint32_t versiondata = nfc.getFirmwareVersion();
  if (!versiondata) {
    Serial.println("PN532 no encontrado :(");
    while (1);  // No seguir si no está el lector NFC
  }
  nfc.SAMConfig();  // Configurar para lectura de tarjetas

  // Servos
  puerta.attach(puertaPin);
  puerta.write(PUERTA_CERRADA);   // Empezar con puerta cerrada
  doorIsOpen = false;

  ventanaPb.attach(ventanaPbPin);
  ventanaPb.write(90);

  ventanaAtico1.attach(ventanaAtico1Pin);
  ventanaAtico1.write(90);

  ventanaAtico2.attach(ventanaAtico2Pin);
  ventanaAtico2.write(90);

  //Distancia atico
  lox.begin();

  //foco atico
  pinMode(focoAticoPin, OUTPUT);

  pinMode(focoPbPin, OUTPUT);

  pinMode(buzzerPin, OUTPUT);
  noTone(buzzerPin);

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C); //Inicializar display

  //Set Up Display
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.display();

  pinMode(rainSensorPin, INPUT);

  Serial.println("Sistema iniciado.");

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
    while(1);
  }

  Serial.println("You're connected to the MQTT broker!");

  mqttClient.onMessage(mqttMessage);

/*
  int msg = mqttClient.parseMessage(); // Esperar mensaje
  if (msg) {
    mqttMessage();
  }
  */

  // Suscribirse a todos los topics
  mqttClient.subscribe(susTopicVentana1);
  mqttClient.subscribe(susTopicVentana2);
  mqttClient.subscribe(susTopicVentana3);
  mqttClient.subscribe(susTopicFocoAtico);
  mqttClient.subscribe(susTopicFocoPb);
  mqttClient.subscribe(susTopicPuerta);

  Serial.println("Suscrito a todos los topics HomeX.");

  mqttClient.beginMessage(pubTopicPuerta);
  mqttClient.print(doorOpen);
  mqttClient.endMessage();

  mqttClient.beginMessage(pubTopicVentana3);
  mqttClient.print(ventana3);
  mqttClient.endMessage();

  mqttClient.beginMessage(pubTopicVentana1);
  mqttClient.print(ventana1);
  mqttClient.endMessage();

  mqttClient.beginMessage(pubTopicVentana2);
  mqttClient.print(ventana2);
  mqttClient.endMessage();

  mqttClient.beginMessage(pubTopicFocoAtico);
  mqttClient.print(aticLight);
  mqttClient.endMessage();

  mqttClient.beginMessage(pubTopicLluvia);
  mqttClient.print(rainInt);
  mqttClient.endMessage();

  delay(1000);
}

void loop() {
  mqttClient.poll();  // Para no perder la comunicacion con el broker

/*
  int msg = mqttClient.parseMessage(); // Esperar mensaje
  if (msg) {
    Serial.println("Mensaje recibido");
    mqttMessage();
  }
  */

  // Tempertaura y Ventanas
  if (millis() - lastSensorRead >= 200) {
    lastSensorRead = millis();
    lastTemp = temperature;
    lastPress = pressure;
    temperature = bmp.readTemperature();
    if(temperature > 100){
      Serial.println("temperatura incorrecta");
      temperature = lastTemp;
      }
    lastPress = pressure;
    pressure = bmp.readPressure();
    pressure = pressure/100;
    if(pressure < 0){
      Serial.println("presion incorrecta");
      pressure = lastPress;
    }
    rain = digitalRead(rainSensorPin);
    VL53L0X_RangingMeasurementData_t measure;
    lox.rangingTest(&measure, false);
    distance = measure.RangeMilliMeter;
    Serial.print("Temperature: ");
    Serial.println(temperature);
    Serial.print("Pressure: ");
    Serial.println(pressure);
    Serial.print("Distance: ");
    Serial.println(distance);
    Serial.println("************");
  }



  percentageLight = map(analogRead(lightSensor), 0.0, 10900.0, 0.0, 100.0);

  /*
  Serial.print("Percentage of light: ");
  Serial.print(percentageLight);
  Serial.println("%");
  */

  if(rain == LOW){
    rainInt = 1;
    mqttClient.beginMessage(pubTopicLluvia);
    mqttClient.print(rainInt);
    mqttClient.endMessage();
  }else{
    rainInt = 0;
    mqttClient.beginMessage(pubTopicLluvia);
    mqttClient.print(rainInt);
    mqttClient.endMessage();
  }

  if(openVentanaAtico1 == 2){
    if(rain == LOW){
      ventanaAtico1.write(90);
      ventana1 = 0;
      mqttClient.beginMessage(pubTopicVentana1);
      mqttClient.print(ventana1);
      mqttClient.endMessage();
    }else if(temperature > 28) {
      ventanaAtico1.write(0);
      ventana1 = 1;
      mqttClient.beginMessage(pubTopicVentana1);
      mqttClient.print(ventana1);
      mqttClient.endMessage();
    }else{
      ventanaAtico1.write(90);
      ventana1 = 0;
      mqttClient.beginMessage(pubTopicVentana1);
      mqttClient.print(ventana1);
      mqttClient.endMessage();
    }
  }else if(openVentanaAtico1 == 0){
    ventanaAtico1.write(90);
    ventana1 = 0;
    mqttClient.beginMessage(pubTopicVentana1);
    mqttClient.print(ventana1);
    mqttClient.endMessage();
  }else if(openVentanaAtico1 == 1){
    ventanaAtico1.write(0);
    ventana1 = 1;
    mqttClient.beginMessage(pubTopicVentana1);
    mqttClient.print(ventana1);
    mqttClient.endMessage();
  }else{
    if(rain == LOW){
      ventanaAtico1.write(90);
      ventana1 = 0;
      mqttClient.beginMessage(pubTopicVentana1);
      mqttClient.print(ventana1);
      mqttClient.endMessage();
    }else if(temperature > 28) {
      ventanaAtico1.write(0);
      ventana1 = 1;
      mqttClient.beginMessage(pubTopicVentana1);
      mqttClient.print(ventana1);
      mqttClient.endMessage();
    }else{
      ventanaAtico1.write(90);
      ventana1 = 0;
      mqttClient.beginMessage(pubTopicVentana1);
      mqttClient.print(ventana1);
      mqttClient.endMessage();
    }
  }

  if(openVentanaAtico2 == 2){
    if(rain == LOW){
      ventanaAtico2.write(90);
      ventana2 = 0;
      mqttClient.beginMessage(pubTopicVentana2);
      mqttClient.print(ventana2);
      mqttClient.endMessage();
    }else if(temperature > 28) {
      ventanaAtico2.write(0);
      ventana2 = 1;
      mqttClient.beginMessage(pubTopicVentana2);
      mqttClient.print(ventana2);
      mqttClient.endMessage();
    }else{
      ventanaAtico2.write(90);
      ventana2 = 0;
      mqttClient.beginMessage(pubTopicVentana2);
      mqttClient.print(ventana2);
      mqttClient.endMessage();
    }
  }else if(openVentanaAtico2 == 0){
    ventanaAtico2.write(90);
    ventana2 = 0;
    mqttClient.beginMessage(pubTopicVentana2);
    mqttClient.print(ventana2);
    mqttClient.endMessage();
  }else if(openVentanaAtico2 == 1){
    ventanaAtico2.write(0);
    ventana2 = 1;
    mqttClient.beginMessage(pubTopicVentana2);
    mqttClient.print(ventana2);
    mqttClient.endMessage();
  }else{
    if(rain == LOW){
      ventanaAtico2.write(90);
      ventana2 = 0;
      mqttClient.beginMessage(pubTopicVentana2);
      mqttClient.print(ventana2);
      mqttClient.endMessage();
    }else if(temperature > 28) {
      ventanaAtico2.write(0);
      ventana2 = 1;
      mqttClient.beginMessage(pubTopicVentana2);
      mqttClient.print(ventana2);
      mqttClient.endMessage();
    }else{
      ventanaAtico2.write(90);
      ventana2 = 0;
      mqttClient.beginMessage(pubTopicVentana2);
      mqttClient.print(ventana2);
      mqttClient.endMessage();
    }
  }

  if(openVentanaPb == 2){
    if(rain == LOW){
      ventanaPb.write(90);
      ventana3 = 0;
        mqttClient.beginMessage(pubTopicVentana3);
        mqttClient.print(ventana3);
        mqttClient.endMessage();

    }else if(temperature > 28) {
      ventanaPb.write(0);
      ventana3 = 1;
      mqttClient.beginMessage(pubTopicVentana3);
      mqttClient.print(ventana3);
      mqttClient.endMessage();
    }else{
      ventanaPb.write(90);
      ventana3 = 0;
      mqttClient.beginMessage(pubTopicVentana3);
      mqttClient.print(ventana3);
      mqttClient.endMessage();
    }
  }else if(openVentanaPb == 0){
    ventanaPb.write(90);
    ventana3 = 0;
    mqttClient.beginMessage(pubTopicVentana3);
    mqttClient.print(ventana3);
    mqttClient.endMessage();
  }else if(openVentanaPb == 1){
    ventanaPb.write(0);
    ventana3 = 1;
    mqttClient.beginMessage(pubTopicVentana3);
    mqttClient.print(ventana3);
    mqttClient.endMessage();
  }else{
    if(rain == LOW){
      ventanaPb.write(90);
      ventana3 = 0;
      mqttClient.beginMessage(pubTopicVentana3);
      mqttClient.print(ventana3);
      mqttClient.endMessage();
    }else if(temperature > 28) {
      ventanaPb.write(0);
      ventana3 = 1;
      mqttClient.beginMessage(pubTopicVentana3);
      mqttClient.print(ventana3);
      mqttClient.endMessage();
    }else{
      ventanaPb.write(90);
      ventana3 = 0;
      mqttClient.beginMessage(pubTopicVentana3);
      mqttClient.print(ventana3);
      mqttClient.endMessage();
    }
  }


  if(distance < 150){
    aticMovement = 1;
    mqttClient.beginMessage(pubTopicMovAtico);
    mqttClient.print(aticMovement);
    mqttClient.endMessage();
    aticMovement = 0;
    if(aticLightOn != 1 && aticLightOn != 0){
      digitalWrite(focoAticoPin, HIGH); //encender foco atico
      focoIsOn = true;
      aticLight = 1;
      focoOffTime = millis() + FOCO_ON_TIME;
      mqttClient.beginMessage(pubTopicFocoAtico);
      mqttClient.print(aticLight);
      mqttClient.endMessage();
    }
  }

  if(aticLightOn == 1){
    digitalWrite(focoAticoPin, HIGH);
  }else if(aticLightOn == 0){
    digitalWrite(focoAticoPin, LOW);
    aticLight = 0;
  }

  if (focoIsOn && millis() >= focoOffTime) {
    digitalWrite(focoAticoPin, LOW);
    focoIsOn = false;
    aticLight = 0;
    mqttClient.beginMessage(pubTopicFocoAtico);
    mqttClient.print(aticLight);
    mqttClient.endMessage();
    Serial.println("Foco apagado automáticamente");
  }


  if(pbLightOn == 2){
    pwmValue = (1.0 - (percentageLight / 100.0)) * 255;
    analogWrite(focoPbPin, pwmValue);
    pbLight = 100.0 - percentageLight;
  }else if(pbLightOn == 1){
    analogWrite(focoPbPin, 240);
    pbLight = 100.0;
  }else if(pbLightOn == 0){
    analogWrite(focoPbPin, 0);
    pbLight = 0.0;
  }else{
    pwmValue = (1.0 - (percentageLight / 100.0)) * 255;
    analogWrite(focoPbPin, pwmValue);
    pbLight = 100.0 - percentageLight;
  }


  // Cierre automático de puerta
  if (doorIsOpen && millis() >= doorCloseTime) {
    puerta.write(PUERTA_CERRADA);    // Cerrar puerta
    doorIsOpen = false;
    doorOpen = 0;
    mqttClient.beginMessage(pubTopicPuerta);
    mqttClient.print(doorOpen);
    mqttClient.endMessage();
    Serial.println("Puerta cerrada automáticamente");
  }

  // Apagado automático de pantalla
  if (OledIsOn && millis() >= OledOffTime) {
    display.clearDisplay();
    display.display();
    OledIsOn = false;
    UIDentered = 0;
  }

  // NFC y Puerta
  uint8_t uid[7];
  uint8_t uidLength;

  if (!doorIsOpen && openDoor == 1) {
        puerta.write(PUERTA_ABIERTA);           // Abrir puerta
        doorIsOpen = true;
        doorOpen = 1;
        openDoor = 0;
        doorCloseTime = millis() + DOOR_OPEN_TIME;  // Programar cierre
        mqttClient.beginMessage(pubTopicPuerta);
        mqttClient.print(doorOpen);
        mqttClient.endMessage();
  }

  // Timeout corto para que NO bloquee el loop si no hay tarjeta
  if (nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLength, 50)){
    Serial.print("Tarjeta detectada. UID length = ");
    Serial.println(uidLength);

    if ((uidLength == allowedUIDSize && giveAccess(uid, uidLength)) || openDoor == 1) {
      Serial.println("ACCESO CONCEDIDO");
      startGoodMelody();
      OledIsOn = true;
      OledOffTime = millis() + OLED_ON_TIME;
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println("Bienvenido");
      display.setCursor(0, 25);
      display.println(people[UIDentered]);
      display.display();

      // Solo abre si no está ya abierta
      if (!doorIsOpen) {
        puerta.write(PUERTA_ABIERTA);           // Abrir puerta
        doorIsOpen = true;
        doorOpen = 1;
        doorCloseTime = millis() + DOOR_OPEN_TIME;  // Programar cierre
        mqttClient.beginMessage(pubTopicPuerta);
        mqttClient.print(doorOpen);
        mqttClient.endMessage();
      }

      openDoor = 0;

    } else {
      Serial.println("ACCESO DENEGADO");
      Serial.print("UID encontrado: ");
      for (uint8_t i = 0; i < uidLength; i++) {
        Serial.print(uid[i], HEX);
        Serial.print(" ");
      }
      startBadMelody();
    }
  }

  updateBuzzer();

  if (millis() - lastMsg > 3000) {
    lastMsg = millis();

    mqttClient.beginMessage(pubTopicTemperatura);
    mqttClient.print(temperature,0);
    mqttClient.endMessage();

    mqttClient.beginMessage(pubTopicPresion);
    mqttClient.print(pressure,0);
    mqttClient.endMessage();

    mqttClient.beginMessage(pubTopicLuz);
    mqttClient.print(percentageLight,0);
    mqttClient.endMessage();

    mqttClient.beginMessage(pubTopicFocoPb);
    mqttClient.print(pbLight,0);
    mqttClient.endMessage();
  }
  delay(50);
}
