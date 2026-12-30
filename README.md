# Painel IoT em tempo real com ESP32 e MQTT

Uma placa ESP32 envia joystick, botões e movimento por Wi-Fi, e um painel em Python mostra tudo ao vivo no navegador e aciona o LED e o buzzer da placa.

Material aberto e gratuito para consulta, estudo e download. É a minha forma de retribuir o que aprendi com a comunidade open source.

## O que faz

- A placa publica as leituras cerca de 6 vezes por segundo e mostra um painel próprio no display.
- O navegador mostra dois mostradores do joystick, os três eixos do acelerômetro, um plano de inclinação e o estado dos botões.
- Os botões do painel ligam o LED e o buzzer da placa a distância.

## Como funciona

```text
ESP32  -- dostolab/sensores -->  Mosquitto (MQTT)  -->  Painel em Streamlit
ESP32  <-- dostolab/comandos --  Mosquitto (MQTT)  <--  Painel em Streamlit
```

## Material

- ESP32 DevKit
- Display TFT de 240x240
- Acelerômetro MPU6050
- Joystick, 5 botões, buzzer e LED
- Um computador ou servidor com o [Mosquitto](https://mosquitto.org/)

## Ligações

| Componente | Pino |
| --- | --- |
| Botões cima, baixo, esquerda e direita | 13, 27, 12 e 14 |
| Botão de tiro | 26 |
| Botão do joystick | 25 |
| Joystick X e Y | 35 e 34 |
| MPU6050 SDA e SCL | 23 e 22 |
| Sensor de toque | 32 |
| Buzzer | 19 |
| LED | 33 |

Os pinos do display ficam no arquivo User_Setup.h da biblioteca TFT_eSPI.

## Bibliotecas da placa

As bibliotecas não acompanham o projeto. Instale pelos links oficiais:

- [PubSubClient](https://github.com/knolleary/pubsubclient)
- [ArduinoJson](https://github.com/bblanchon/ArduinoJson) (o código foi escrito no formato da versão 6)
- [Adafruit MPU6050](https://github.com/adafruit/Adafruit_MPU6050)
- [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI)

## Como usar

**Na placa**

1. Em `firmware/mosquitto_dashboard_v2`, copie `config.example.h` para `config.h` e preencha a rede e o endereço do Mosquitto.
2. Configure o display no User_Setup.h da TFT_eSPI.
3. Abra a pasta na Arduino IDE, escolha a placa e a porta e clique em Carregar.

**No computador**

1. Deixe o Mosquitto ligado.
2. Na pasta `painel`, copie `config.example.py` para `config.py` e coloque o endereço do Mosquitto.
3. Instale e rode:

   ```bash
   pip install -r requirements.txt
   streamlit run app.py
   ```

Não tem a placa? Veja a mesma tela com dados simulados no [Simulador do painel IoT](https://github.com/3DostoProjects/simulador-painel-iot).

## Segurança

O exemplo conecta ao Mosquitto sem usuário e senha, então use só na sua rede local. Para usar pela internet, ative usuário, senha e TLS no Mosquitto e ajuste a conexão nos dois códigos.

## Licença

MIT. Veja o arquivo [LICENSE](LICENSE).

---

**Dostoiewsky Carvalho** | [DostoLab Tecnologia LTDA](https://dostolab.com.br)
