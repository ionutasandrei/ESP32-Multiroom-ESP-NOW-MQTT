
#include <WiFi.h>
#include <esp_now.h>
#include <PubSubClient.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Configurare Wi-Fi
const char* ssid = "Andrei";
const char* password = "12345678";

// Configurare MQTT
const char* mqtt_server = "10.105.135.197";
const int mqtt_port = 1883;

WiFiClient espClient;
PubSubClient client(espClient);

// Configurare OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET -1

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

bool oledFunctional = false;

// Structura datelor primite
struct SensorData {
  uint8_t nodeID;
  float temperatura;
  float umiditate;
  uint32_t seq;
};

struct ReceivedData {
  SensorData sensor;
  int rssi;
};

// Starea fiecarui nod
struct NodeStatus {
  float temperatura;
  float umiditate;
  int rssi;
  uint32_t seq;
  unsigned long ultimaReceptie;
  bool receptionat;
};

NodeStatus noduri[2] = {};

QueueHandle_t coadaDate;

unsigned long ultimaIncercare = 0;
unsigned long ultimaAfisare = 0;

const unsigned long TIMEOUT_NOD = 15000;
const unsigned long INTERVAL_OLED = 1000;

// Receptie ESP-NOW
void OnDataRecv(const esp_now_recv_info_t *info,
                const uint8_t *data, int len) {

  if (len != sizeof(SensorData)) {
    return;
  }

  ReceivedData mesaj;

  memcpy(&mesaj.sensor, data, sizeof(SensorData));
  mesaj.rssi = info->rx_ctrl->rssi;

  xQueueSend(coadaDate, &mesaj, 0);
}

// Verificarea starii nodului
bool nodOnline(int index) {

  return noduri[index].receptionat &&
         (millis() - noduri[index].ultimaReceptie
          < TIMEOUT_NOD);
}

// Actualizarea afisajului OLED
void actualizareOLED() {

  if (!oledFunctional) {
    return;
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setTextWrap(false);

  for (int i = 0; i < 2; i++) {

    int y = i * 16;

    display.setCursor(0, y);
    display.print("N");
    display.print(i + 1);
    display.print(": ");

    if (noduri[i].receptionat) {

      display.print(noduri[i].temperatura, 1);
      display.print("C ");
      display.print(noduri[i].umiditate, 1);
      display.print("%");

    } else {

      display.print("--.-C --.-%");
    }

    display.setCursor(0, y + 8);

    if (nodOnline(i)) {
      display.print("ONLINE");
    } else {
      display.print("OFFLINE");
    }

    // Starea conexiunilor gateway
    display.setCursor(66, y + 8);

    if (i == 0) {

      if (WiFi.status() == WL_CONNECTED) {
        display.print("WiFi:OK");
      } else {
        display.print("WiFi:ERR");
      }

    } else {

      if (client.connected()) {
        display.print("MQTT:OK");
      } else {
        display.print("MQTT:ERR");
      }
    }
  }

  display.display();
}

void setup() {

  Serial.begin(115200);

  // Initializare OLED
  Wire.begin(21, 22);

  oledFunctional =
    display.begin(SSD1306_SWITCHCAPVCC, 0x3C);

  if (oledFunctional) {

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 0);
    display.println("SMART MULTIROOM");

    display.setCursor(0, 8);
    display.println("ESP32 GATEWAY");

    display.setCursor(0, 16);
    display.println("Initializare...");

    display.display();

    Serial.println("OLED initializat!");

  } else {

    Serial.println("Eroare initializare OLED!");
  }

  // Creare coada de mesaje
  coadaDate = xQueueCreate(20, sizeof(ReceivedData));

  if (coadaDate == NULL) {
    Serial.println("Eroare creare coada!");
    return;
  }

  // Conectare Wi-Fi
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password);

  Serial.println("Conectare la hotspot...");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Wi-Fi conectat!");

  Serial.print("Adresa IP: ");
  Serial.println(WiFi.localIP());

  Serial.print("Canal Wi-Fi: ");
  Serial.println(WiFi.channel());

  // Initializare ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("Eroare initializare ESP-NOW!");

    if (oledFunctional) {
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println("Eroare ESP-NOW!");
      display.display();
    }

    return;
  }

  esp_now_register_recv_cb(OnDataRecv);

  Serial.println("ESP-NOW initializat!");

  // Configurare MQTT
  client.setServer(mqtt_server, mqtt_port);
  client.setBufferSize(512);
  client.setSocketTimeout(3);

  Serial.println("Gateway pregatit!");

  actualizareOLED();
}

void loop() {

  if (coadaDate == NULL) {
    delay(1000);
    return;
  }

  // Verificare conexiune MQTT
  if (WiFi.status() == WL_CONNECTED) {

    if (!client.connected()) {

      if (millis() - ultimaIncercare >= 3000) {

        ultimaIncercare = millis();

        if (client.connect("MultiRoom-Gateway")) {

          Serial.println("MQTT conectat!");

        } else {

          Serial.print("Eroare MQTT: ");
          Serial.println(client.state());
        }
      }
    }

    client.loop();
  }

  // Prelucrare date primite
  ReceivedData mesaj;

  while (xQueueReceive(coadaDate, &mesaj, 0)
         == pdTRUE) {

    SensorData d = mesaj.sensor;

    if (d.nodeID != 1 && d.nodeID != 2) {
      continue;
    }

    // Actualizare stare nod
    int index = d.nodeID - 1;

    noduri[index].temperatura = d.temperatura;
    noduri[index].umiditate = d.umiditate;
    noduri[index].rssi = mesaj.rssi;
    noduri[index].seq = d.seq;
    noduri[index].ultimaReceptie = millis();
    noduri[index].receptionat = true;

    // Pregatire mesaj MQTT
    char topic[64];
    char payload[256];

    snprintf(topic, sizeof(topic),
             "multiroom/n%d/data", d.nodeID);

    snprintf(payload, sizeof(payload),
      "{\"node\":\"N%d\","
      "\"temperature\":%.1f,"
      "\"humidity\":%.1f,"
      "\"rssi\":%d,"
      "\"seq\":%lu}",
      d.nodeID,
      d.temperatura,
      d.umiditate,
      mesaj.rssi,
      (unsigned long)d.seq);

    Serial.println("-------------------------");
    Serial.println(topic);
    Serial.println(payload);

    // Publicare MQTT
    if (WiFi.status() == WL_CONNECTED &&
        client.connected()) {

      if (client.publish(topic, payload)) {

        Serial.println("Date publicate MQTT!");

      } else {

        Serial.println("Eroare publicare!");
      }
    }
  }

  // Actualizare OLED la fiecare secunda
  if (millis() - ultimaAfisare >= INTERVAL_OLED) {

    ultimaAfisare = millis();

    actualizareOLED();
  }

  delay(10);
}
