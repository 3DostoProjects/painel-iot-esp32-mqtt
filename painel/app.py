# Painel IoT com ESP32 e MQTT
# Dostoiewsky Carvalho | DostoLab Tecnologia LTDA | https://dostolab.com.br
# Licença: veja o arquivo LICENSE

import streamlit as st
import paho.mqtt.client as mqtt
import json
import time
import plotly.graph_objects as go

from config import MQTT_HOST, MQTT_PORTA  # copie config.example.py para config.py

st.set_page_config(page_title="DostoLab IoT Premium", page_icon="🛰️", layout="wide")

# 1. PONTE DE DADOS (THREAD-SAFE)
@st.cache_resource
def get_data_store():
    return {
        'potX': 0, 'potY': 0, 'accX': 0, 'accY': 0, 'accZ': 0,
        'up': 0, 'down': 0, 'left': 0, 'right': 0, 'fire': 0, 'joy': 0, 'touch': 0
    }

data_store = get_data_store()

# 2. CONEXÃO MQTT (Paho v2)
@st.cache_resource
def init_mqtt():
    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)

    def on_connect(client, userdata, flags, rc, properties=None):
        if rc == 0:
            client.subscribe("dostolab/sensores")

    def on_message(client, userdata, msg):
        try:
            payload = json.loads(msg.payload.decode('utf-8'))
            data_store.update(payload)
        except Exception:
            pass

    client.on_connect = on_connect
    client.on_message = on_message
    client.connect(MQTT_HOST, MQTT_PORTA, 60)
    client.loop_start() 
    return client

mqtt_client = init_mqtt()

# 3. UI COMPONENTS (Gauges e Gráficos)
def create_gauge(value, title, max_val):
    fig = go.Figure(go.Indicator(
        mode = "gauge+number", value = value,
        title = {'text': title, 'font': {'size': 24}},
        gauge = {'axis': {'range': [None, max_val]}, 'bar': {'color': "#00ffcc"}, 'bgcolor': "rgba(0,0,0,0)", 'borderwidth': 2, 'bordercolor': "gray"}
    ))
    fig.update_layout(height=250, margin=dict(l=10, r=10, t=70, b=10), paper_bgcolor="rgba(0,0,0,0)")
    return fig

# ------------------------------------------------------------------
# PLANO INERCIAL 2D (ACELERÔMETRO)
# ------------------------------------------------------------------
def create_accelerometer_plane(x, y, limit=10):
    fig = go.Figure()

    # Cursor
    fig.add_trace(go.Scatter(
        x=[x],
        y=[y],
        mode="markers",
        marker=dict(size=18, color="#00ffcc"),
        name="Aceleração"
    ))

    fig.update_layout(
        height=350,
        xaxis=dict(
            range=[-limit, limit],
            zeroline=True,
            zerolinecolor="gray",
            showgrid=True,
            gridcolor="rgba(200,200,200,0.2)",
            title="Eixo X (m/s²)"
        ),
        yaxis=dict(
            range=[-limit, limit],
            zeroline=True,
            zerolinecolor="gray",
            showgrid=True,
            gridcolor="rgba(200,200,200,0.2)",
            title="Eixo Y (m/s²)"
        ),
        paper_bgcolor="rgba(0,0,0,0)",
        plot_bgcolor="rgba(0,0,0,0)",
        margin=dict(l=40, r=40, t=40, b=40),
        showlegend=False
    )

    fig.update_yaxes(scaleanchor="x", scaleratio=1)
    return fig

# 4. RENDERIZAÇÃO
st.title("🛰️ Centro de Comando DostoLab")
st.markdown("---")

col1, col2 = st.columns(2)
with col1: st.plotly_chart(create_gauge(data_store.get('potX', 0), "Joystick X", 4095), width="stretch")
with col2: st.plotly_chart(create_gauge(data_store.get('potY', 0), "Joystick Y", 4095), width="stretch")

st.subheader("📐 Telemetria Inercial (MPU6050)")
c1, c2, c3 = st.columns(3)
c1.metric("Eixo X (m/s²)", f"{data_store.get('accX', 0):.2f}")
c2.metric("Eixo Y (m/s²)", f"{data_store.get('accY', 0):.2f}")
c3.metric("Eixo Z (m/s²)", f"{data_store.get('accZ', 0):.2f}")

# Acelerômetro (Visual Gráfico)
st.subheader("🕸️ Plano Inercial (Visualização Gráfica)")
st.plotly_chart(
    create_accelerometer_plane(
        data_store.get('accX', 0),
        data_store.get('accY', 0)
    ),
    width="stretch"
)

st.subheader("🕹️ Status dos Controles")
cols = st.columns(6)
b_states = ['up', 'down', 'left', 'right', 'fire', 'joy']
b_icons = ['⬆️ Up', '⬇️ Down', '⬅️ Left', '➡️ Right', '🔥 Fire', '🔘 Joy']

for i, btn in enumerate(b_states):
    status = "🟢 ON" if data_store.get(btn, 0) == 1 else "🔴 OFF"
    cols[i].markdown(f"**{b_icons[i]}**<br>{status}", unsafe_allow_html=True)

st.markdown("---")
st.subheader("⚡ Atuadores (Comandos Remotos)")
ctrl1, ctrl2 = st.columns(2)

with ctrl1:
    led_toggle = st.toggle("💡 Acionar Flash LED (Pino 33)")
    if led_toggle != st.session_state.get('last_led', False):
        mqtt_client.publish("dostolab/comandos", json.dumps({"led": 1 if led_toggle else 0}))
        st.session_state['last_led'] = led_toggle

with ctrl2:
    buzzer_toggle = st.toggle("🔊 Acionar Buzzer (Pino 19)")
    if buzzer_toggle != st.session_state.get('last_buzzer', False):
        mqtt_client.publish("dostolab/comandos", json.dumps({"buzzer": 1 if buzzer_toggle else 0}))
        st.session_state['last_buzzer'] = buzzer_toggle

time.sleep(0.3)
st.rerun()
