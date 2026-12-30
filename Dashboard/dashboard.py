
import streamlit as st
import pandas as pd
import sqlite3
import plotly.express as px

from datetime import datetime
from pathlib import Path

DB_PATH = Path(__file__).parent / "multiroom.db"
OFFLINE_TIMEOUT = 15

st.set_page_config(
    page_title="Smart MultiRoom IoT",
    page_icon="📡",
    layout="wide"
)

st.markdown("""
<style>
.stApp {
    background-color: #0b1120;
    color: #e2e8f0;
}
.block-container {
    padding-top: 2rem;
    padding-bottom: 2rem;
}
[data-testid="stMetric"] {
    background-color: #172033;
    border: 1px solid #334155;
    border-radius: 12px;
    padding: 15px;
}
[data-testid="stMetricValue"] {
    color: #f8fafc;
}
[data-testid="stMetricLabel"] {
    color: #94a3b8;
}
h1, h2, h3 {
    color: #f8fafc;
}
</style>
""", unsafe_allow_html=True)


def load_data():
    with sqlite3.connect(DB_PATH, timeout=5) as conn:
        df = pd.read_sql_query("""
            SELECT id, timestamp, node,
                   temperature, humidity, rssi, seq
            FROM measurements
            ORDER BY id DESC
            LIMIT 20000
        """, conn)

    df["timestamp"] = pd.to_datetime(
        df["timestamp"], errors="coerce"
    )

    return df.dropna(
        subset=["timestamp"]
    ).sort_values("id")


def signal_quality(rssi):
    if rssi >= -50:
        return "Excelent"
    elif rssi >= -65:
        return "Foarte bun"
    elif rssi >= -75:
        return "Bun"
    elif rssi >= -85:
        return "Slab"
    else:
        return "Foarte slab"


st.title("📡 Smart MultiRoom IoT Monitor")

st.caption(
    "Sistem inteligent de monitorizare a mediului "
    "si a comunicatiilor radio | ESP-NOW • MQTT • ESP32"
)

with st.sidebar:
    st.header("Configurare monitorizare")

    interval = st.selectbox(
        "Interval de afisare",
        [15, 30, 60, 180, 1440],
        index=1,
        format_func=lambda x: (
            f"{x} minute" if x < 60
            else f"{x // 60} ore"
        )
    )

    st.divider()

    st.subheader("Arhitectura sistemului")

    st.markdown("""
    - Nod N1 - ESP32 + DHT22
    - Nod N2 - ESP32 + DHT22
    - Gateway ESP32
    - Protocol ESP-NOW
    - Broker MQTT Mosquitto
    - Baza de date SQLite
    - Interfata Streamlit
    """)

    st.info("Actualizare automata: 3 secunde")
    st.caption("Prag OFFLINE: 15 secunde")


@st.fragment(run_every="3s")
def dashboard():

    try:
        df = load_data()
    except Exception as e:
        st.error(f"Eroare baza de date: {e}")
        return

    now = datetime.now()

    st.caption(
        "Ultima actualizare: "
        + now.strftime("%d.%m.%Y %H:%M:%S")
    )

    if df.empty:
        st.warning("Se asteapta date de la senzori.")
        return

    states = {}

    for node in ["N1", "N2"]:
        data = df[df["node"] == node]

        if data.empty:
            states[node] = (None, False, None)
        else:
            last = data.iloc[-1]

            age = max(
                0,
                (now - last["timestamp"]).total_seconds()
            )

            states[node] = (
                last,
                age <= OFFLINE_TIMEOUT,
                age
            )

    online_count = sum(
        int(state[1]) for state in states.values()
    )

    a, b, c, d = st.columns(4)

    a.metric("Noduri active", f"{online_count}/2")
    b.metric("Noduri inactive", 2 - online_count)
    c.metric("Masuratori incarcate", len(df))
    d.metric("Protocol radio", "ESP-NOW")

    st.divider()

    columns = st.columns(2)

    for index, node in enumerate(["N1", "N2"]):

        last, online, age = states[node]

        with columns[index]:
            with st.container(border=True):

                st.subheader(
                    f"🏠 Incaperea {index + 1} - {node}"
                )

                if online:
                    st.success("🟢 ONLINE")
                else:
                    st.error("🔴 OFFLINE")

                if last is None:
                    st.warning("Nu exista masuratori.")
                    continue

                m1, m2 = st.columns(2)

                m1.metric(
                    "🌡️ Temperatura",
                    f"{last['temperature']:.1f} °C"
                )

                m2.metric(
                    "💧 Umiditate",
                    f"{last['humidity']:.1f} %"
                )

                m3, m4 = st.columns(2)

                m3.metric(
                    "📶 Semnal RSSI",
                    f"{int(last['rssi'])} dBm"
                )

                m4.metric(
                    "📦 Numar pachet",
                    int(last["seq"])
                )

                rssi = int(last["rssi"])

                quality = max(
                    0, min(100, 2 * (rssi + 100))
                )

                st.write(
                    "Calitate semnal: "
                    + signal_quality(rssi)
                )

                st.progress(quality / 100)

                st.caption(
                    f"Ultimul mesaj: acum {int(age)} secunde"
                )

                if not online:
                    st.warning(
                        "Sunt afisate ultimele valori "
                        "receptionate inainte de intrerupere."
                    )

    st.divider()

    if online_count == 2:
        st.success(
            "Sistem operational. Ambele noduri "
            "transmit date."
        )

    elif online_count == 1:
        st.warning(
            "Un nod este indisponibil. Monitorizarea "
            "continua pentru nodul functional."
        )

    else:
        st.error(
            "Ambele noduri sunt indisponibile. "
            "Verificati alimentarea si comunicatia."
        )

    start = now - pd.Timedelta(minutes=interval)

    recent = df[
        df["timestamp"] >= start
    ].copy()

    st.header("📊 Analiza masuratorilor")

    if recent.empty:
        st.info("Nu exista date in intervalul selectat.")
        return

    def draw_chart(column, title, unit):

        fig = px.line(
            recent,
            x="timestamp",
            y=column,
            color="node",
            labels={
                "timestamp": "Data si ora",
                column: unit,
                "node": "Nod"
            },
            color_discrete_map={
                "N1": "#38bdf8",
                "N2": "#f59e0b"
            },
            template="plotly_dark"
        )

        fig.update_layout(
            height=330,
            paper_bgcolor="#0b1120",
            plot_bgcolor="#111827",
            margin=dict(l=20, r=20, t=20, b=20),
            legend_title_text="Nod senzor"
        )

        st.subheader(title)

        st.plotly_chart(
            fig,
            use_container_width=True,
            key=f"chart_{column}"
        )

    draw_chart(
        "temperature",
        "🌡️ Evolutia temperaturii",
        "Temperatura (°C)"
    )

    draw_chart(
        "humidity",
        "💧 Evolutia umiditatii",
        "Umiditate (%)"
    )

    draw_chart(
        "rssi",
        "📶 Evolutia semnalului radio",
        "RSSI (dBm)"
    )

    st.divider()

    st.header("Statistici pe fiecare nod")

    stats = recent.groupby("node").agg(
        Temperatura_medie=("temperature", "mean"),
        Temperatura_minima=("temperature", "min"),
        Temperatura_maxima=("temperature", "max"),
        Umiditate_medie=("humidity", "mean"),
        RSSI_mediu=("rssi", "mean"),
        Masuratori=("id", "count")
    ).round(2)

    st.dataframe(
        stats,
        use_container_width=True
    )

    st.subheader("Ultimele 20 de masuratori")

    st.dataframe(
        df.sort_values(
            "id", ascending=False
        ).head(20),
        use_container_width=True,
        hide_index=True
    )

    csv = recent.to_csv(
        index=False
    ).encode("utf-8-sig")

    st.download_button(
        label="Descarca masuratorile CSV",
        data=csv,
        file_name="multiroom_measurements.csv",
        mime="text/csv"
    )

    st.divider()

    st.caption(
        "Smart MultiRoom IoT | "
        "Retea de senzori pentru mai multe incaperi "
        "cu gateway ESP-NOW–MQTT"
    )


dashboard()
