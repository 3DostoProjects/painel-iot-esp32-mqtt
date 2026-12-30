/*
 * Painel IoT com ESP32 e MQTT: código da placa
 * Dostoiewsky Carvalho | DostoLab Tecnologia LTDA | https://dostolab.com.br
 * Licença: veja o arquivo LICENSE
 */

/* DostoLab Board v2

1. O Gargalo da Tela Preta (Heap Fragmentation)
Quando inicializamos o Wi-Fi, o cliente MQTT e a biblioteca ArduinoJson, 
o ESP32 consome uma fatia considerável da RAM e fragmenta o restante. 
Um Sprite de 240x240 pixels em 16-bit (padrão da TFT_eSPI) exige 
115.200 bytes (115KB) de memória RAM contígua.
2. A Solução (8-bit Color Depth)
Com spr.setColorDepth(8), a exigência cai para 1 byte por pixel. 
O consumo do framebuffer caiu pela metade: 57.600 bytes (57.6KB). 
*/

#include "config.h"  // copie config.example.h para config.h
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <TFT_eSPI.h> // Biblioteca do Display

const char* ssid = WIFI_SSID;
const char* password = WIFI_SENHA;
const char* mqtt_server = MQTT_SERVIDOR;

// PINOUT DOSTOLAB BOARD
#define BUZZER_PIN 19     
#define btnUp 13     
#define btnLeft 12   
#define btnRight 14  
#define btnDown 27
#define btnFire 26   
#define bJoy 25      
#define fLed 33      
#define potX 35
#define potY 34
#define touchPin 32
#define I2C_SDA 23
#define I2C_SCL 22

WiFiClient espClient;
PubSubClient client(espClient);
Adafruit_MPU6050 mpu;
unsigned long lastMsg = 0;

// INSTÂNCIAS DO DISPLAY E SPRITE
TFT_eSPI tft = TFT_eSPI(); 
TFT_eSprite spr = TFT_eSprite(&tft);

// LATCHING MEMORY
bool stateUp = false, stateDown = false, stateLeft = false;
bool stateRight = false, stateFire = false, stateJoy = false;

void setup_wifi() {
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.drawString("Iniciando DostoLab OS...", 10, 10, 2);
  tft.drawString("Conectando Wi-Fi...", 10, 30, 2);
  
  WiFi.begin(ssid, password);
  int cursorX = 130;
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    tft.drawString(".", cursorX, 30, 2);
    cursorX += 5;
  }
  tft.drawString("Wi-Fi OK!", 10, 50, 2);

// --- INSERÇÃO DA EXIBIÇÃO DO IP E DELAY ---
  String ipStr = "IP: " + WiFi.localIP().toString();
  tft.drawString(ipStr, 10, 70, 2);
  delay(2500); // Aguarda 2,5 segundos para dar tempo de ler o IP na tela
  // ------------------------------------------

}

void callback(char* topic, byte* payload, unsigned int length) {
  StaticJsonDocument<256> doc;
  deserializeJson(doc, payload, length);
  if (doc.containsKey("led")) digitalWrite(fLed, doc["led"] == 1 ? HIGH : LOW);
  if (doc.containsKey("buzzer")) digitalWrite(BUZZER_PIN, doc["buzzer"] == 1 ? HIGH : LOW);
}

void reconnect() {
  while (!client.connected()) {
    tft.drawString("Conectando MQTT...", 10, 70, 2);
    if (client.connect("DostoLab_Board")) {
      client.subscribe("dostolab/comandos"); 
      tft.fillScreen(TFT_BLACK); 
    } else {
      delay(5000);
    }
  }
}

// FUNÇÃO DE RENDERIZAÇÃO DO HUD PREMIUM
void drawMiniDashboard(float ax, float ay, int px, int py) {
  spr.fillSprite(TFT_BLACK); 

  // 1. HEADER
  spr.setTextColor(TFT_CYAN, TFT_BLACK);
  spr.drawString("DOSTOLAB BOARD v2", 10, 10, 2); 
  
  if(client.connected()) spr.fillCircle(220, 15, 4, TFT_GREEN);
  else spr.fillCircle(220, 15, 4, TFT_RED);
  spr.drawLine(0, 30, 240, 30, TFT_DARKGREY);

  // 2. DADOS DOS JOYSTICKS
  spr.setTextColor(TFT_WHITE, TFT_BLACK);
  spr.drawString("Joy X:", 10, 40, 2);
  spr.drawRect(60, 40, 100, 10, TFT_WHITE);
  spr.fillRect(60, 40, map(px, 0, 4095, 0, 100), 10, TFT_CYAN);

  spr.drawString("Joy Y:", 10, 55, 2);
  spr.drawRect(60, 55, 100, 10, TFT_WHITE);
  spr.fillRect(60, 55, map(py, 0, 4095, 0, 100), 10, TFT_CYAN);

  // 3. STATUS DOS BOTÕES (Painel Lateral Esquerdo)
  int btn_y = 80;
  int step = 25;
  
  spr.fillCircle(10, btn_y + 6, 4, stateUp ? TFT_GREEN : TFT_DARKGREY);
  spr.drawString("UP", 20, btn_y, 2);
  
  spr.fillCircle(10, btn_y + step + 6, 4, stateDown ? TFT_GREEN : TFT_DARKGREY);
  spr.drawString("DWN", 20, btn_y + step, 2);
  
  spr.fillCircle(10, btn_y + 2*step + 6, 4, stateLeft ? TFT_GREEN : TFT_DARKGREY);
  spr.drawString("LFT", 20, btn_y + 2*step, 2);
  
  spr.fillCircle(10, btn_y + 3*step + 6, 4, stateRight ? TFT_GREEN : TFT_DARKGREY);
  spr.drawString("RGT", 20, btn_y + 3*step, 2);
  
  spr.fillCircle(10, btn_y + 4*step + 6, 4, stateFire ? TFT_RED : TFT_DARKGREY);
  spr.drawString("FIRE", 20, btn_y + 4*step, 2);
  
  spr.fillCircle(10, btn_y + 5*step + 6, 4, stateJoy ? TFT_YELLOW : TFT_DARKGREY);
  spr.drawString("JOY", 20, btn_y + 5*step, 2);

  // 4. PLANO INERCIAL (RADAR / MIRA) - Movido para a Direita
  int box_x = 85, box_y = 80, box_size = 145; 
  
  spr.drawRect(box_x, box_y, box_size, box_size, TFT_DARKGREY);
  spr.drawLine(box_x + box_size/2, box_y, box_x + box_size/2, box_y + box_size, TFT_DARKGREY);
  spr.drawLine(box_x, box_y + box_size/2, box_x + box_size, box_y + box_size/2, TFT_DARKGREY);

  int cursor_x = map(ax * 100, -1000, 1000, box_x, box_x + box_size); 
  int cursor_y = map(ay * 100, 1000, -1000, box_y, box_y + box_size); 

  cursor_x = constrain(cursor_x, box_x, box_x + box_size); 
  cursor_y = constrain(cursor_y, box_y, box_y + box_size); 

  spr.drawLine(cursor_x - 8, cursor_y, cursor_x + 8, cursor_y, TFT_GREEN);
  spr.drawLine(cursor_x, cursor_y - 8, cursor_x, cursor_y + 8, TFT_GREEN);
  spr.drawCircle(cursor_x, cursor_y, 4, TFT_RED);

  // 5. PUSH PARA O DISPLAY
  spr.pushSprite(0, 0);
}

void setup() {
  pinMode(BUZZER_PIN, OUTPUT); pinMode(fLed, OUTPUT);
  pinMode(btnUp, INPUT_PULLUP); pinMode(btnLeft, INPUT_PULLUP);
  pinMode(btnRight, INPUT_PULLUP); pinMode(btnDown, INPUT_PULLUP);
  pinMode(btnFire, INPUT_PULLUP); pinMode(bJoy, INPUT_PULLUP);

  tft.init();
  tft.setRotation(3); // Correção de orientação aplicada
  tft.fillScreen(TFT_BLACK);
  
  spr.setColorDepth(8);
  spr.createSprite(240, 240); 

  setup_wifi();
  client.setServer(mqtt_server, MQTT_PORTA);
  client.setCallback(callback);

  Wire.begin(I2C_SDA, I2C_SCL);
  mpu.begin();
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  if (digitalRead(btnUp) == LOW) stateUp = true;
  if (digitalRead(btnDown) == LOW) stateDown = true;
  if (digitalRead(btnLeft) == LOW) stateLeft = true;
  if (digitalRead(btnRight) == LOW) stateRight = true;
  if (digitalRead(btnFire) == LOW) stateFire = true;
  if (digitalRead(bJoy) == LOW) stateJoy = true;

  unsigned long now = millis();
  if (now - lastMsg > 150) { 
    lastMsg = now;
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    int pX = analogRead(potX);
    int pY = analogRead(potY);

    StaticJsonDocument<256> doc;
    doc["potX"] = pX; doc["potY"] = pY;
    doc["accX"] = a.acceleration.x; doc["accY"] = a.acceleration.y; doc["accZ"] = a.acceleration.z;
    
    doc["up"] = stateUp ? 1 : 0; doc["down"] = stateDown ? 1 : 0;
    doc["left"] = stateLeft ? 1 : 0; doc["right"] = stateRight ? 1 : 0;
    doc["fire"] = stateFire ? 1 : 0; doc["joy"] = stateJoy ? 1 : 0;
    doc["touch"] = touchRead(touchPin) < 40 ? 1 : 0;

    char buffer[256];
    serializeJson(doc, buffer);
    client.publish("dostolab/sensores", buffer);

    drawMiniDashboard(a.acceleration.x, a.acceleration.y, pX, pY);

    stateUp = (digitalRead(btnUp) == LOW); stateDown = (digitalRead(btnDown) == LOW);
    stateLeft = (digitalRead(btnLeft) == LOW); stateRight = (digitalRead(btnRight) == LOW);
    stateFire = (digitalRead(btnFire) == LOW); stateJoy = (digitalRead(bJoy) == LOW);
  }
}
