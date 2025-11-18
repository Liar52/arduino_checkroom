#include <Arduino.h>
#include <WiFiS3.h>
#include <ArduinoMqttClient.h>
#include <LiquidCrystal.h>
#include <NTPClient.h>
#include <WiFiUdp.h>

// CONFIGURACIÓN WiFi 
const char* ssid = "TEEMO";
const char* password = "8enero2004";

// CONFIGURACIÓN EMQX 
const char* mqtt_broker = "j00dfd28.ala.us-east-1.emqxsl.com"; 
const int mqtt_port = 8883;
const char* mqtt_username = "Josue";
const char* mqtt_password = "Flores";
const char* mqtt_topic = "iot/aula/rooms/SALA-205/data";

// CONFIGURACIÓN LCD
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

// CONFIGURACIÓN LEDs 
#define LED_VERDE 8
#define LED_AMARILLO 9
#define LED_ROJO 10

// CONFIGURACIÓN BOTÓN 
#define BOTON_PIN 7

// CONFIGURACIÓN HORA (NTP) 
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", -10800, 60000); 

WiFiSSLClient sslClient;
MqttClient mqttClient(sslClient);

int estado = 0;  // 0=Libre, 1=Reservada, 2=Ocupada
bool botonPrev = HIGH;

unsigned long lastPublishTime = 0;
const long publishInterval = 5000;

unsigned long lastReconnectAttempt = 0;
const long reconnectInterval = 5000;

unsigned long lastTimeUpdate = 0;
const long timeUpdateInterval = 1000;

String numeroSala = "205";

// Protótipos
void actualizarEstado();
void actualizarPantalla();
void publicarEstado();
void conectarWiFi();
void conectarMQTT();

void setup() {
  Serial.begin(115200);
  
  lcd.begin(16, 2);
  lcd.clear();
  lcd.print("Iniciando...");

  pinMode(LED_VERDE, OUTPUT);
  pinMode(LED_AMARILLO, OUTPUT);
  pinMode(LED_ROJO, OUTPUT);
  pinMode(BOTON_PIN, INPUT_PULLUP);

  actualizarEstado();

  conectarWiFi();

  timeClient.begin();
  timeClient.update();

  conectarMQTT();

  lcd.clear();
  actualizarPantalla();
}

void loop() {
  if (millis() - lastTimeUpdate >= timeUpdateInterval) {
    timeClient.update();
    lastTimeUpdate = millis();
    actualizarPantalla();
  }

  if (!mqttClient.connected()) {
    unsigned long now = millis();
    if (now - lastReconnectAttempt > reconnectInterval) {
      lastReconnectAttempt = now;
      conectarMQTT();
    }
  } else {
    mqttClient.poll();
  }

  bool botonActual = digitalRead(BOTON_PIN);
  if (botonPrev == HIGH && botonActual == LOW) {
    estado++;
    if (estado > 2) estado = 0;
    actualizarEstado();
    actualizarPantalla();
    publicarEstado();
    delay(250);
  }
  botonPrev = botonActual;

  if (millis() - lastPublishTime >= publishInterval) {
    publicarEstado();
    lastPublishTime = millis();
  }
}

void conectarWiFi() {
  Serial.print("Conectando a WiFi: ");
  Serial.println(ssid);
  lcd.clear();
  lcd.print("Conectando WiFi");

  WiFi.begin(ssid, password);

  int intentos = 0;
  while (WiFi.status() != WL_CONNECTED && intentos < 20) {
    delay(500);
    Serial.print(".");
    lcd.setCursor(intentos % 16, 1);
    lcd.print(".");
    intentos++;
  }

  lcd.clear();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✓ WiFi conectado");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    lcd.print("WiFi OK");
    lcd.setCursor(0, 1);
    lcd.print(WiFi.localIP());
    delay(2000);
  } else {
    Serial.println("\n✗ WiFi fallo");
    lcd.print("WiFi Error");
    delay(2000);
  }
}

void conectarMQTT() {
  if (WiFi.status() != WL_CONNECTED) return;

  Serial.print("Conectando a EMQX...");
  lcd.clear();
  lcd.print("Conectando MQTT");

  String clientId = "ArduinoR4_Sala" + numeroSala;
  mqttClient.setId(clientId.c_str());
  mqttClient.setUsernamePassword(mqtt_username, mqtt_password);

  if (!mqttClient.connect(mqtt_broker, mqtt_port)) {
    Serial.print("\n✗ MQTT fallo: ");
    Serial.println(mqttClient.connectError());
    lcd.clear();
    lcd.print("MQTT Error");
    delay(1500);
    return;
  }

  Serial.println("\n✓ MQTT conectado");
  lcd.clear();
  lcd.print("MQTT OK");
  delay(1500);

  publicarEstado();
}

void actualizarEstado() {
  switch (estado) {
    case 0:
      digitalWrite(LED_VERDE, HIGH);
      digitalWrite(LED_AMARILLO, LOW);
      digitalWrite(LED_ROJO, LOW);
      Serial.println("Estado: Libre");
      break;
    case 1:
      digitalWrite(LED_VERDE, LOW);
      digitalWrite(LED_AMARILLO, HIGH);
      digitalWrite(LED_ROJO, LOW);
      Serial.println("Estado: Reservada");
      break;
    case 2:
      digitalWrite(LED_VERDE, LOW);
      digitalWrite(LED_AMARILLO, LOW);
      digitalWrite(LED_ROJO, HIGH);
      Serial.println("Estado: Ocupada");
      break;
  }
}

void actualizarPantalla() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Sala ");
  lcd.print(numeroSala);
  lcd.print(" ");
  String estadoTexto = "";
  switch (estado) {
    case 0: estadoTexto = "Libre"; break;
    case 1: estadoTexto = "Reser"; break;
    case 2: estadoTexto = "Ocupa"; break;
  }
  lcd.print(estadoTexto);

  lcd.setCursor(0, 1);
  lcd.print(timeClient.getFormattedTime());

  lcd.setCursor(14, 1);
  lcd.print(WiFi.status() == WL_CONNECTED ? "W" : "w");
  lcd.print(mqttClient.connected() ? "M" : "m");
}

void publicarEstado() {
  if (!mqttClient.connected()) return;

  String estadoTexto;
  switch (estado) {
    case 0: estadoTexto = "libre"; break;
    case 1: estadoTexto = "reservada"; break;
    case 2: estadoTexto = "ocupada"; break;
  }

  /*String mensaje = "{";
  mensaje += "\"sala\":\"" + numeroSala + "\",";
  mensaje += "\"estado\":\"" + estadoTexto + "\",";
  mensaje += "\"hora\":\"" + timeClient.getFormattedTime() + "\",";
  mensaje += "\"timestamp\":" + String(millis());
  mensaje += "}";*/
  
  String mensaje = "{";
  mensaje += "\"deviceId\":\"SALA-" + numeroSala + "\",";
  mensaje += "\"status\":\"" + estadoTexto + "\",";
  mensaje += "\"timestamp\":" + String(millis());
  mensaje += "}";

  mqttClient.beginMessage(mqtt_topic);
  mqttClient.print(mensaje);
  mqttClient.endMessage();

  Serial.println("Publicado: " + mensaje);
}
