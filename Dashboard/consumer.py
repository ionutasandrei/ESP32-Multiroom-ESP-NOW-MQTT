
import json
import sqlite3
from datetime import datetime
from pathlib import Path
import paho.mqtt.client as mqtt

MQTT_HOST = "127.0.0.1"
MQTT_PORT = 1883
MQTT_TOPIC = "multiroom/+/data"

DB_PATH = Path(__file__).parent / "multiroom.db"

conn = sqlite3.connect(DB_PATH)

conn.execute("PRAGMA journal_mode=WAL")

conn.execute("""
    CREATE TABLE IF NOT EXISTS measurements (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        timestamp TEXT NOT NULL,
        node TEXT NOT NULL,
        temperature REAL,
        humidity REAL,
        rssi INTEGER,
        seq INTEGER
    )
""")

conn.commit()


def on_connect(client, userdata, flags,
               reason_code, properties):

    if reason_code == 0:
        print("Conectat la serverul MQTT!")
        client.subscribe(MQTT_TOPIC)
        print("Abonat la:", MQTT_TOPIC)
    else:
        print("Eroare MQTT:", reason_code)


def on_message(client, userdata, msg):

    try:
        data = json.loads(msg.payload.decode())

        node = data["node"]
        temperature = float(data["temperature"])
        humidity = float(data["humidity"])
        rssi = int(data["rssi"])
        seq = int(data["seq"])

        if node not in ("N1", "N2"):
            return

        timestamp = datetime.now().isoformat(
            timespec="seconds"
        )

        conn.execute("""
            INSERT INTO measurements
            (timestamp, node, temperature,
             humidity, rssi, seq)
            VALUES (?, ?, ?, ?, ?, ?)
        """, (
            timestamp, node, temperature,
            humidity, rssi, seq
        ))

        conn.commit()

        print(
            f"{timestamp} | {node} | "
            f"Temp: {temperature:.1f} C | "
            f"Umid: {humidity:.1f}% | "
            f"RSSI: {rssi} dBm | "
            f"Pachet: {seq}"
        )

    except Exception as e:
        print("Eroare procesare:", e)


client = mqtt.Client(
    mqtt.CallbackAPIVersion.VERSION2,
    client_id="MultiRoom-Consumer"
)

client.on_connect = on_connect
client.on_message = on_message

print("Smart MultiRoom - Colector MQTT")
print("Baza de date:", DB_PATH)

try:
    client.connect(MQTT_HOST, MQTT_PORT, 60)
    client.loop_forever()
except KeyboardInterrupt:
    print("Colector oprit.")
finally:
    client.disconnect()
    conn.close()
