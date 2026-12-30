
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <DHT.h>

#define DHTPIN 4
#define DHTTYPE DHT22
#define NODE_ID 2

DHT dht(DHTPIN, DHTTYPE);

uint8_t gatewayAddress[] = {
  0x20, 0x50, 0x0D, 0x5A, 0x4B, 0xFC
};

struct SensorData {
  uint8_t nodeID;
  float temperatura;
  float umiditate;
  uint32_t seq;
};

SensorData dateTrimise;
uint32_t contor = 0;
bool radioReady = false;

int gasesteCanal() {
  int n = WiFi.scanNetworks();

  int canal = 0;

  for (int i = 0; i < n; i++) {
    if (WiFi.SSID(i) == "Andrei") {
      canal = WiFi.channel(i);
      break;
    }
  }

  WiFi.scanDelete();
  return canal;
}
void setup() {
  Serial.begin(115200);
  dht.begin();

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(500);

  
int canal = gasesteCanal();

while (canal == 0) {
  Serial.println("Caut hotspotul Andrei...");
  delay(2000);
  canal = gasesteCanal();
}

esp_wifi_set_channel(canal, WIFI_SECOND_CHAN_NONE);

Serial.print("Canal detectat automat: ");
Serial.println(canal);

  if (esp_now_init() != ESP_OK) {
    Serial.println("Eroare initializare ESP-NOW!");
    return;
  }

  esp_now_peer_info_t peerInfo = {};

  memcpy(peerInfo.peer_addr, gatewayAddress, 6);
  peerInfo.channel = 0;
  peerInfo.ifidx = WIFI_IF_STA;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Eroare adaugare gateway!");
    return;
  }

  radioReady = true;

  Serial.println("Nod N2 initializat!");
  delay(2000);
}

void loop() {
  if (!radioReady) {
    delay(1000);
    return;
  }

  float temperatura = dht.readTemperature();
  float umiditate = dht.readHumidity();

  if (isnan(temperatura) || isnan(umiditate)) {
    Serial.println("Eroare citire DHT22!");
    delay(3000);
    return;
  }

  dateTrimise.nodeID = NODE_ID;
  dateTrimise.temperatura = temperatura;
  dateTrimise.umiditate = umiditate;
  dateTrimise.seq = ++contor;

  esp_err_t rezultat = esp_now_send(
    gatewayAddress,
    (uint8_t *)&dateTrimise,
    sizeof(dateTrimise)
  );

  Serial.println("-------------------------");

  Serial.print("Nod: N");
  Serial.println(NODE_ID);

  Serial.print("Pachet: ");
  Serial.println(contor);

  Serial.print("Temperatura: ");
  Serial.print(temperatura, 1);
  Serial.println(" C");

  Serial.print("Umiditate: ");
  Serial.print(umiditate, 1);
  Serial.println(" %");

  if (rezultat == ESP_OK) {
    Serial.println("Pachet acceptat pentru transmisie");
  } else {
    Serial.println("Eroare transmisie!");
  }

  delay(3000);
}
