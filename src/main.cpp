#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "config.h"

#define LED1_R   2
#define LED1_G   13
#define LED1_B   14

#define LED2_R   33
#define LED2_G   32
#define LED2_B   25

#define BTN_GARCOM   21
#define BTN_CERVEJA  22

WiFiClientSecure espClient;
PubSubClient    client(espClient);

// ==== Funções de LED ====
void setLed1Red()   { digitalWrite(LED1_R, HIGH); digitalWrite(LED1_G, LOW);  digitalWrite(LED1_B, LOW); }
void setLed1Green() { digitalWrite(LED1_R, LOW);  digitalWrite(LED1_G, HIGH); digitalWrite(LED1_B, LOW); }
void setLed1Blue()  { digitalWrite(LED1_R, LOW);  digitalWrite(LED1_G, LOW);  digitalWrite(LED1_B, HIGH); }

void setLed2Red()   { digitalWrite(LED2_R, LOW);  digitalWrite(LED2_G, HIGH); digitalWrite(LED2_B, HIGH); }
void setLed2Green() { digitalWrite(LED2_R, HIGH); digitalWrite(LED2_G, LOW);  digitalWrite(LED2_B, HIGH); }
void setLed2Blue()  { digitalWrite(LED2_R, HIGH); digitalWrite(LED2_G, HIGH); digitalWrite(LED2_B, LOW); }

// ===== MQTT Callback =====
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  JsonDocument doc;
  auto err = deserializeJson(doc, payload, length);
  if (err) return;

  String status = doc["status"] | "";
  String pedido = doc["pedido"] | "";
  String item_id= doc["item_id"]| "";

  status.toLowerCase();
  pedido.toLowerCase();
  item_id.toLowerCase();

  if (status == "aceito") {
    if (pedido == "chamar_garcom")      setLed1Blue();
    else if (pedido == "item" && item_id=="cerveja") setLed2Blue();
  }
  else if (status == "concluido") {
    setLed1Green();
    setLed2Green();
  }
}

// ===== Setup WiFi =====
void setup_wifi() {
  Serial.begin(115200);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries++ < 20) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(WiFi.status()==WL_CONNECTED ? "\nWiFi conectado!" : "\nFalha no WiFi");
}

// ===== Reconnect MQTT =====
void reconnect() {
  while (!client.connected()) {
    String clientId = "esp32-mesa" + String(MESA_ID) + "-" + WiFi.macAddress();
    if (client.connect(clientId.c_str(), MQTT_USER, MQTT_PASSWORD)) {
      Serial.println("MQTT conectado!");
      // inscreve no tópico de status
      String topic = String("restaurante/") + RESTAURANTE_ID + "/mesa/" + String(MESA_ID) + "/status";
      client.subscribe(topic.c_str());
      Serial.print("Inscrito em: "); Serial.println(topic);
    } else {
      Serial.print("MQTT falhou, rc="); Serial.print(client.state());
      delay(2000);
    }
  }
}

// ===== Setup =====
void setup() {
  pinMode(LED1_R, OUTPUT); pinMode(LED1_G, OUTPUT); pinMode(LED1_B, OUTPUT);
  pinMode(LED2_R, OUTPUT); pinMode(LED2_G, OUTPUT); pinMode(LED2_B, OUTPUT);
  pinMode(BTN_GARCOM, INPUT_PULLUP);
  pinMode(BTN_CERVEJA, INPUT_PULLUP);

  setup_wifi();

  espClient.setInsecure();              // TLS sem verificar certificado
  client.setServer(MQTT_SERVER, MQTT_PORT);
  client.setCallback(mqttCallback);

  setLed1Green();
  setLed2Green();
}

// ===== Loop =====
void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  static bool lastGarcom = HIGH, lastCerveja = HIGH;
  bool btnG = digitalRead(BTN_GARCOM);
  bool btnC = digitalRead(BTN_CERVEJA);

  if (btnG==LOW && lastGarcom==HIGH) {
    String topic   = String("restaurante/") + RESTAURANTE_ID + "/mesa/" + String(MESA_ID) + "/pedido";
    String payload = "{\"mesa_id\":" + String(MESA_ID) + 
                     ",\"pedido\":\"chamar_garcom\"" +
                     ",\"timestamp\":" + String(millis()/1000) + "}";
    client.publish(topic.c_str(), payload.c_str());
    setLed1Red();
    Serial.println("Chamado de garçom enviado!");
    delay(300);
  }
  lastGarcom = btnG;

  if (btnC==LOW && lastCerveja==HIGH) {
    String topic   = String("restaurante/") + RESTAURANTE_ID + "/mesa/" + String(MESA_ID) + "/pedido";
    String payload = "{\"mesa_id\":" + String(MESA_ID) + 
                     ",\"pedido\":\"item\"" +
                     ",\"item_id\":\"cerveja\"" +
                     ",\"timestamp\":" + String(millis()/1000) + "}";
    client.publish(topic.c_str(), payload.c_str());
    setLed2Red();
    Serial.println("Pedido de cerveja enviado!");
    delay(300);
  }
  lastCerveja = btnC;
}
