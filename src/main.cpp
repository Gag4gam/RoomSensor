#include <Arduino.h>
#include <WiFi.h> // Letra 'F' maiúscula é o padrão correto
#include <PubSubClient.h>
#include "DHT.h"

#define DHTPIN 4     
#define DHTTYPE DHT22   

DHT dht(DHTPIN, DHTTYPE);

// --- Configurações de Wi-Fi ---
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// --- Configurações do Broker MQTT (Mudamos para o HiveMQ) ---
const char* mqtt_server = "broker.emqx.io";
const int mqtt_port = 1883;

// --- Tópicos MQTT (Faltava declarar isso) ---
const char* topic_temp = "gabriel/telemetria/temperatura";
const char* topic_umid = "gabriel/telemetria/umidade";
const char* topic_hic  = "gabriel/telemetria/fluxocalor";

// --- Instâncias de Rede ---
WiFiClient espClient;
PubSubClient client(espClient);

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Conectando à rede Wi-Fi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi conectado com sucesso!");
  Serial.print("Endereço IP: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Tentando conexão com o Broker MQTT...");
    
    String clientId = "ESP32Client-";
    clientId += String(random(0xffff), HEX);
    
    if (client.connect(clientId.c_str())) {
      Serial.println(" Conectado!");
    } else {
      Serial.print(" Falhou, erro rc=");
      Serial.print(client.state());
      Serial.println(" Tentando novamente em 5 segundos...");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println(F("Iniciando a leitura do Sensor DHT22..."));

  dht.begin();
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop(); 

  delay(2000);

  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    Serial.println(F("Falha ao ler o sensor DHT!"));
    return;
  }

  float hic = dht.computeHeatIndex(t, h, false);

  String tempString = String(t, 2); 
  String umidString = String(h, 2);
  String hicString  = String(hic, 2);

  // --- Os comandos abaixo enviam de fato os dados para o servidor MQTT ---
  client.publish(topic_temp, tempString.c_str());
  client.publish(topic_umid, umidString.c_str());
  client.publish(topic_hic, hicString.c_str());

  // Imprime no painel apenas para você confirmar que leu e enviou
  Serial.print(F("Enviado -> Umidade: "));
  Serial.print(umidString);
  Serial.print(F("%  Temp: "));
  Serial.print(tempString);
  Serial.print(F("°C  Fluxo de Calor: "));
  Serial.print(hicString);
  Serial.println(F("°C"));
}