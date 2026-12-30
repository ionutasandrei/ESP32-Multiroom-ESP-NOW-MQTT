

\# Rețea de senzori pentru mai multe încăperi,

\# cu gateway ESP-NOW–MQTT



\## 1. Descrierea proiectului



Proiectul urmărește realizarea unei rețele

wireless de senzori pentru monitorizarea

temperaturii și umidității.



Sistemul utilizează două noduri ESP32 echipate

cu senzori DHT22 și un gateway ESP32 care

recepționează datele prin ESP-NOW și le

transmite către un broker MQTT.



Datele sunt salvate într-o bază de date SQLite

și sunt afișate în timp real prin intermediul

unei aplicații web dezvoltate cu Streamlit.



\## 2. Obiectivele proiectului



\- Monitorizarea temperaturii și umidității.

\- Comunicație wireless prin ESP-NOW.

\- Integrarea protocoalelor ESP-NOW și MQTT.

\- Monitorizarea nivelului semnalului RSSI.

\- Detectarea automată a nodurilor inactive.

\- Reconectarea automată a nodurilor.

\- Afișarea locală a datelor pe OLED.

\- Stocarea și reprezentarea grafică a datelor.

\- Exportul măsurătorilor în format CSV.



\## 3. Arhitectura sistemului



```mermaid

flowchart TD

&#x20;   N1\["ESP32 N1 + DHT22"] -->|ESP-NOW| GW

&#x20;   N2\["ESP32 N2 + DHT22"] -->|ESP-NOW| GW

&#x20;   GW\["ESP32 Gateway"] -->|I2C| OLED\["OLED 128x32"]

&#x20;   GW -->|Wi-Fi / MQTT| MQTT\["Mosquitto - Docker"]

&#x20;   MQTT --> PY\["Python Consumer"]

&#x20;   PY --> DB\["SQLite"]

&#x20;   DB --> DASH\["Streamlit Dashboard"]

&#x20;   DASH --> CSV\["Export CSV"]

```



\## 4. Componente hardware



| Componentă | Cantitate |

|---|---:|

| ESP32 DevKit V1 | 3 |

| Senzor DHT22 | 2 |

| OLED I2C 0,91 inch 128x32 | 1 |

| Breadboard | 2 |

| Cabluri Dupont | Diverse |

| Cabluri USB | 3 |



\## 5. Conexiuni hardware



\### Senzor DHT22 - nodurile N1 și N2



| DHT22 | ESP32 |

|---|---|

| VCC | 3V3 |

| OUT | GPIO4 |

| GND | GND |



\### Afișaj OLED - Gateway



| OLED | ESP32 |

|---|---|

| GND | GND |

| VCC | 3V3 |

| SCL | GPIO22 |

| SDA | GPIO21 |



Adresa I2C utilizată: 0x3C.



\## 6. Tehnologii software



\- Arduino IDE

\- ESP-NOW

\- Wi-Fi

\- MQTT

\- Eclipse Mosquitto

\- Docker Desktop

\- Python

\- SQLite

\- Streamlit

\- Pandas



\## 7. Biblioteci Arduino



\- DHT sensor library

\- Adafruit Unified Sensor

\- PubSubClient

\- Adafruit SSD1306

\- Adafruit GFX Library



\## 8. Structura proiectului



```text

ESP32-Multiroom-ESP-NOW-MQTT/

├── Firmware/

│   ├── N1\_ESP\_NOW\_AUTO/

│   ├── N2\_ESP\_NOW\_AUTO/

│   └── GW\_ESP\_NOW\_MQTT\_OLED/

├── Dashboard/

│   ├── .streamlit/

│   ├── consumer.py

│   ├── dashboard.py

│   └── requirements.txt

├── MQTT/

├── Documentation/

├── Screenshots/

├── Data/

├── README.md

└── .gitignore

```



\## 9. Instalare și rulare



\### 9.1. Pornirea brokerului MQTT



Din folderul MQTT:



```bash

docker compose up -d

```



Brokerul utilizează portul TCP 1883.



\### 9.2. Configurarea plăcilor ESP32



Se instalează suportul ESP32 în Arduino IDE.



Se selectează placa DOIT ESP32 DEVKIT V1.



Se configurează datele rețelei Wi-Fi,

adresa IP a brokerului MQTT și adresele MAC

necesare comunicației ESP-NOW.



Se încarcă programele corespunzătoare

celor două noduri și gateway-ului.



\### 9.3. Instalarea bibliotecilor Python



Din folderul Dashboard, în Windows:



```cmd

python -m venv venv

venv\\Scripts\\activate

python -m pip install -r requirements.txt

```



\### 9.4. Pornirea aplicației de colectare



```cmd

python consumer.py

```



\### 9.5. Pornirea dashboard-ului



Într-o fereastră CMD separată, din folderul

Dashboard, cu mediul virtual activat:



```cmd

python -m streamlit run dashboard.py

```



Interfața web poate fi accesată la adresa

indicată de Streamlit, implicit:



http://localhost:8501



\## 10. Comunicația MQTT



Topicuri utilizate:



\- multiroom/n1/data

\- multiroom/n2/data



Exemplu de mesaj JSON:



```json

{

&#x20; "node": "N1",

&#x20; "temperature": 23.2,

&#x20; "humidity": 42.5,

&#x20; "rssi": -45,

&#x20; "seq": 125

}

```



\## 11. Funcționalitățile dashboard-ului



\- Afișarea temperaturii și umidității.

\- Monitorizarea nodurilor ONLINE și OFFLINE.

\- Reprezentarea grafică a temperaturii.

\- Reprezentarea grafică a umidității.

\- Monitorizarea nivelului RSSI.

\- Calcularea statisticilor măsurătorilor.

\- Afișarea ultimelor măsurători.

\- Exportul datelor în format CSV.



\## 12. Detectarea nodurilor inactive



Un nod este considerat OFFLINE dacă nu sunt

recepționate date timp de 15 secunde.



Ultimele valori măsurate sunt păstrate.



Celălalt nod continuă să funcționeze

independent.



După reconectarea alimentării, nodul revine

automat în starea ONLINE.



\## 13. Afișajul OLED



Gateway-ul afișează local:



\- Temperatura nodului N1.

\- Umiditatea nodului N1.

\- Temperatura nodului N2.

\- Umiditatea nodului N2.

\- Starea ONLINE/OFFLINE a nodurilor.

\- Starea conexiunii Wi-Fi.

\- Starea conexiunii MQTT.



\## 14. Teste efectuate



| Test | Rezultat |

|---|---|

| Citirea senzorilor DHT22 | Reușit |

| Comunicație ESP-NOW | Reușit |

| Conectare Wi-Fi | Reușit |

| Publicare MQTT | Reușit |

| Stocare SQLite | Reușit |

| Afișare Streamlit | Reușit |

| Deconectare nod N1 | Reușit |

| Deconectare nod N2 | Reușit |

| Reconectare automată | Reușit |

| Afișare OLED | Reușit |

| Export CSV | Reușit |



\## 15. Limitări și dezvoltări ulterioare



\- Extinderea rețelei cu noduri suplimentare.

\- Testarea razei de acoperire în clădiri.

\- Alimentarea nodurilor cu baterii.

\- Implementarea alertelor automate.

\- Securizarea comunicației MQTT.

\- Optimizarea consumului energetic.



\## 16. Concluzii



Sistemul realizat demonstrează posibilitatea

integrării comunicației ESP-NOW cu protocolul

MQTT într-o arhitectură IoT distribuită.



Testele efectuate au confirmat funcționarea

independentă a nodurilor, monitorizarea

parametrilor de mediu, detectarea întreruperilor

și revenirea automată în funcționare.



\## 17. Autor



Ionutaș Andrei Lucian



Universitatea Tehnică din Cluj-Napoca

Centrul Universitar Nord din Baia Mare



Domeniul: Calculatoare și Tehnologia Informației



Programul de master:

Sisteme inteligente în internetul lucrurilor



An universitar: 2026–2027



