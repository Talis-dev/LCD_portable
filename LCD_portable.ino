#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <WiFiManager.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP8266HTTPClient.h>
#include <ArduinoJson.h>
#include <ArduinoOTA.h>
#include <EEPROM.h>

// ==================== CONFIGURAÇÕES ====================
#define LCD_ADDRESS 0x27

#define BUZZER_PIN 14    // D5
#define BUTTON_OK_PIN 12 // D6
#define BATTERY_PIN A0

#define BATTERY_MAX_VOLTAGE 8.0
#define BATTERY_MIN_VOLTAGE 6.0
#define BATTERY_LOW_THRESHOLD 25
#define ADC_MAX_VALUE 1024.0
#define VOLTAGE_DIVIDER_RATIO 0.125

#define OTA_HOSTNAME "LCD_MONITOR"
#define OTA_PASSWORD "admin123"

#define EEPROM_SIZE 512
#define EEPROM_SERVER_URL_ADDR 0
#define EEPROM_KEEPALIVE_URL_ADDR 100
#define MAX_SERVER_URL_LENGTH 100
#define MAX_KEEPALIVE_URL_LENGTH 150

// Estados do sistema
enum SystemState {
  STATE_READY,
  STATE_SHOWING_POSITION,
  STATE_REQUESTING,
  STATE_RECEIVING,
  STATE_OTA_UPDATE
};

// ==================== VARIÁVEIS GLOBAIS ====================
LiquidCrystal_I2C lcd(LCD_ADDRESS, 20, 4);
WiFiManager wifiManager;
ESP8266WebServer server(80);
WiFiClient wifiClient;

String currentPosition = "";
int currentCamara = 1;
String serverURL = "http://192.168.1.100:3000";
String keepAliveWebhookURL = ""; // URL webhook keep-alive (vazio = usar serverURL/keepalive)
SystemState currentState = STATE_READY;
bool buttonPressed = false;
unsigned long lastButtonPress = 0;
unsigned long lastServerCheck = 0;
unsigned long lastBatteryCheck = 0;
unsigned long lastWiFiCheck = 0;
bool batteryAlertShown = false;
unsigned long lastBatteryAlert = 0;
unsigned long lastKeepAlive = 0;

// Filtro EMA para suavizar leitura da bateria
float batteryVoltageFiltered = 0.0;
bool batteryFilterInitialized = false;

const unsigned long DEBOUNCE_DELAY = 200;
const unsigned long SERVER_CHECK_INTERVAL = 5000;
const unsigned long BATTERY_CHECK_INTERVAL = 2000;
const unsigned long WIFI_CHECK_INTERVAL = 3000;
const unsigned long BATTERY_ALERT_INTERVAL = 30000;
const unsigned long KEEP_ALIVE_INTERVAL = 10000;

// Configurações do filtro de bateria
const int BATTERY_SAMPLE_COUNT = 50;        // Número de amostras por leitura
const float BATTERY_EMA_ALPHA = 0.1;        // Fator de suavização (0.1 = muito suave)

// ==================== FUNÇÕES DE EEPROM ====================
void saveServerURL(String url) {
  Serial.println("Salvando URL na EEPROM: " + url);
  
  // Limpar área de memória
  for (int i = 0; i < MAX_SERVER_URL_LENGTH; i++) {
    EEPROM.write(EEPROM_SERVER_URL_ADDR + i, 0);
  }
  
  // Salvar tamanho da string
  int urlLength = url.length();
  if (urlLength > MAX_SERVER_URL_LENGTH - 1) {
    urlLength = MAX_SERVER_URL_LENGTH - 1;
  }
  
  // Salvar URL
  for (int i = 0; i < urlLength; i++) {
    EEPROM.write(EEPROM_SERVER_URL_ADDR + i, url[i]);
  }
  
  // Adicionar terminador nulo
  EEPROM.write(EEPROM_SERVER_URL_ADDR + urlLength, '\0');
  
  EEPROM.commit();
  Serial.println("URL salva com sucesso!");
}

void loadServerURL() {
  Serial.println("Carregando URL da EEPROM...");
  
  char buffer[MAX_SERVER_URL_LENGTH];
  int i = 0;
  
  // Ler URL da EEPROM
  while (i < MAX_SERVER_URL_LENGTH - 1) {
    char c = EEPROM.read(EEPROM_SERVER_URL_ADDR + i);
    if (c == '\0' || c == 255) { // 255 = memória vazia
      break;
    }
    buffer[i] = c;
    i++;
  }
  buffer[i] = '\0';
  
  // Verificar se há uma URL válida salva
  if (i > 0 && (String(buffer).startsWith("http://") || String(buffer).startsWith("https://"))) {
    serverURL = String(buffer);
    Serial.println("URL carregada da EEPROM: " + serverURL);
  } else {
    Serial.println("Nenhuma URL válida encontrada. Usando padrão: " + serverURL);
  }
}

void saveKeepAliveWebhookURL(String url) {
  Serial.println("Salvando webhook keep-alive na EEPROM: " + url);
  
  // Limpar área de memória
  for (int i = 0; i < MAX_KEEPALIVE_URL_LENGTH; i++) {
    EEPROM.write(EEPROM_KEEPALIVE_URL_ADDR + i, 0);
  }
  
  // Salvar URL
  int urlLength = url.length();
  if (urlLength > MAX_KEEPALIVE_URL_LENGTH - 1) {
    urlLength = MAX_KEEPALIVE_URL_LENGTH - 1;
  }
  
  for (int i = 0; i < urlLength; i++) {
    EEPROM.write(EEPROM_KEEPALIVE_URL_ADDR + i, url[i]);
  }
  
  // Adicionar terminador nulo
  EEPROM.write(EEPROM_KEEPALIVE_URL_ADDR + urlLength, '\0');
  
  EEPROM.commit();
  Serial.println("Webhook keep-alive salvo com sucesso!");
}

void loadKeepAliveWebhookURL() {
  Serial.println("Carregando webhook keep-alive da EEPROM...");
  
  char buffer[MAX_KEEPALIVE_URL_LENGTH];
  int i = 0;
  
  // Ler URL da EEPROM
  while (i < MAX_KEEPALIVE_URL_LENGTH - 1) {
    char c = EEPROM.read(EEPROM_KEEPALIVE_URL_ADDR + i);
    if (c == '\0' || c == 255) { // 255 = memória vazia
      break;
    }
    buffer[i] = c;
    i++;
  }
  buffer[i] = '\0';
  
  // Verificar se há uma URL válida salva
  if (i > 0 && (String(buffer).startsWith("http://") || String(buffer).startsWith("https://"))) {
    keepAliveWebhookURL = String(buffer);
    Serial.println("Webhook keep-alive carregado: " + keepAliveWebhookURL);
  } else {
    Serial.println("Nenhum webhook configurado. Usando padrão: serverURL/keepalive");
    keepAliveWebhookURL = "";
  }
}

// ==================== SETUP ====================//
void setup() {
  Serial.begin(115200);
  Serial.println("\n\n=== Sistema de Indicação de Posições ===");
  
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BUTTON_OK_PIN, INPUT_PULLUP);
  pinMode(BATTERY_PIN, INPUT);
  
  Wire.begin(4, 5);
  lcd.begin();
  lcd.backlight();
  lcd.clear();
  
  // Inicializar EEPROM e carregar URL do servidor
  EEPROM.begin(EEPROM_SIZE);
  loadServerURL();
  loadKeepAliveWebhookURL();
  
  checkWiFiReset();
  initBigChars();  
  
  beepStartup();
  showSplashScreen();
  delay(2000);
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Configurando WiFi...");
  
  // ========== CALLBACKS DO WIFIMANAGER ==========
  
  // Callback quando entra em modo de configuração (AP)
  wifiManager.setAPCallback([](WiFiManager *myWiFiManager) {
    Serial.println("Entrando em modo de configuração AP");
    
    lcd.clear();
    lcd.setCursor(3, 0);
    lcd.print("MODO CONFIG");
    lcd.setCursor(0, 1);
    lcd.print("SSID: LCD_MONITOR");
    lcd.setCursor(0, 2);
    lcd.print("IP: 192.168.4.1");
    lcd.setCursor(0, 3);
    lcd.print("Acesse para config");
    
    // Beep de alerta
    tone(BUZZER_PIN, 1500, 200);
    delay(250);
    tone(BUZZER_PIN, 1800, 200);
  });
  
  // Callback quando salva configuração
  wifiManager.setSaveConfigCallback([]() {
    Serial.println("Configuração WiFi salva!");
    
    lcd.clear();
    lcd.setCursor(2, 1);
    lcd.print("CONFIGURACAO");
    lcd.setCursor(4, 2);
    lcd.print("SALVA!");
    
    beepSuccess();
    delay(1500);
    
    // Mostrar tentando conectar
    lcd.clear();
    lcd.setCursor(0, 1);
    lcd.print("Conectando ao WiFi");
    lcd.setCursor(6, 2);
    lcd.print("Aguarde...");
  });
  
  // ========== CONFIGURAÇÕES DO WIFIMANAGER ==========
  
  wifiManager.setConfigPortalTimeout(180); // 3 minutos
  wifiManager.setConnectTimeout(30);
  wifiManager.setConnectRetries(3);
  
  // Definir modo WiFi
  WiFi.mode(WIFI_STA);
  WiFi.persistent(true);
  
  // ========== TENTAR CONECTAR ==========
  
  Serial.println("Tentando conectar ao WiFi...");
  
  if (!wifiManager.autoConnect("LCD_MONITOR")) {
    Serial.println("Falha ao conectar após timeout");
    
    lcd.clear();
    lcd.setCursor(1, 0);
    lcd.print("TIMEOUT CONFIG");
    lcd.setCursor(0, 1);
    lcd.print("Falha ao conectar");
    lcd.setCursor(0, 2);
    lcd.print("Verifique config");
    lcd.setCursor(0, 3);
    lcd.print("Reiniciando...");
    
    beepError();
    delay(3000);
    ESP.restart();
  }
  
  // ========== CONEXÃO BEM-SUCEDIDA ==========
  
  if (WiFi.status() == WL_CONNECTED) {
    lcd.clear();
    lcd.setCursor(2, 0);
    lcd.print("WiFi Conectado!");
    lcd.setCursor(0, 1);
    lcd.print("SSID: ");
    lcd.print(WiFi.SSID());
    lcd.setCursor(0, 2);
    lcd.print("IP: ");
    lcd.print(WiFi.localIP());
    lcd.setCursor(0, 3);
    lcd.print("RSSI: ");
    lcd.print(WiFi.RSSI());
    lcd.print(" dBm");
    
    // Debug
    Serial.println("=== WiFi Conectado ===");
    Serial.print("SSID: ");
    Serial.println(WiFi.SSID());
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    Serial.print("MAC: ");
    Serial.println(WiFi.macAddress());
    Serial.print("RSSI: ");
    Serial.println(WiFi.RSSI());
    Serial.println("======================");
    
    beepSuccess();
    delay(3000);
  }
  
  setupOTA();
  setupWebServer();

  Serial.println("Sistema inicializado!");
  Serial.println("OTA Habilitado - Hostname: " + String(OTA_HOSTNAME));
  updateDisplay();
}


// ==================== NOVA FUNÇÃO: RESETAR WIFI ====================
void checkWiFiReset() {
  lcd.setCursor(0, 0);
  lcd.print("Segure OK para");
  lcd.setCursor(0, 1);
  lcd.print("resetar WiFi");
  
  unsigned long startTime = millis();
  bool buttonHeld = true;
  
  // Verificar se botão está pressionado por 5 segundos
  while (millis() - startTime < 5000) {
    if (digitalRead(BUTTON_OK_PIN) == HIGH) {
      buttonHeld = false;
      break;
    }
    
    // Mostrar contagem regressiva
    int remaining = 5 - ((millis() - startTime) / 1000);
    lcd.setCursor(0, 2);
    lcd.print("                    ");
    lcd.setCursor(0, 2);
    lcd.print("Aguarde... ");
    lcd.print(remaining);
    lcd.print("s");
    
    delay(100);
  }
  
  if (buttonHeld) {
    // Resetar configurações WiFi
    lcd.clear();
    lcd.setCursor(0, 1);
    lcd.print("Resetando WiFi...");
    
    wifiManager.resetSettings();
    
    lcd.setCursor(0, 2);
    lcd.print("WiFi Resetado!");
    
    tone(BUZZER_PIN, 2000, 500);
    delay(2000);
    
    lcd.clear();
    lcd.setCursor(0, 1);
    lcd.print("Reiniciando...");
    delay(1000);
    
    ESP.restart();
  }
  
  lcd.clear();
}

// ==================== LOOP COM RECONEXÃO AUTOMÁTICA ====================
void loop() {
  ArduinoOTA.handle();
  server.handleClient();
  checkButton();
  
  if (millis() - lastBatteryCheck > BATTERY_CHECK_INTERVAL) {
    lastBatteryCheck = millis();
    checkBatteryLevel();
    
    if (currentState == STATE_SHOWING_POSITION || currentState == STATE_READY) {
      updateStatusBar();
    }
  }
  
  if (millis() - lastWiFiCheck > WIFI_CHECK_INTERVAL) {
    lastWiFiCheck = millis();
    
    // MELHORADO: Reconexão automática
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("WiFi desconectado. Tentando reconectar...");
      
      static unsigned long lastReconnectAttempt = 0;
      if (millis() - lastReconnectAttempt > 30000) { // Tentar a cada 30s
        lastReconnectAttempt = millis();
        
        lcd.clear();
        lcd.setCursor(0, 1);
        lcd.print("Reconectando WiFi...");
        
        WiFi.reconnect();
        
        // Aguardar 10 segundos pela conexão
        unsigned long startAttempt = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 10000) {
          delay(500);
          Serial.print(".");
        }
        
        if (WiFi.status() == WL_CONNECTED) {
          Serial.println("\nReconectado!");
          beepSuccess();
        } else {
          Serial.println("\nFalha na reconexão");
          beepError();
        }
        
        updateDisplay();
      }
    }
  }
  
  // Keep-alive não bloqueante
  if (millis() - lastKeepAlive > KEEP_ALIVE_INTERVAL) {
    lastKeepAlive = millis();
    sendKeepAlive();
  }
}

void showSplashScreen() {
  lcd.clear();
  lcd.setCursor(3, 1);
  lcd.print("SISTEMA DE");
  lcd.setCursor(4, 2);
  lcd.print("POSICIONAMENTO");
  lcd.setCursor(0, 3);
  lcd.print("V1.0.0 by: talis_dev");
  
}

void showMessage(String title, String message) {
  lcd.clear();
  lcd.setCursor((20 - title.length()) / 2, 1);
  lcd.print(title);
  lcd.setCursor((20 - message.length()) / 2, 2);
  lcd.print(message);
}

void updateDisplay() {
  lcd.clear();
  
  switch (currentState) {
    case STATE_READY:
      lcd.setCursor(2, 0);
      lcd.print("PRONTO PARA");
      lcd.setCursor(1, 1);
      lcd.print("NOVA POSICAO");
      lcd.setCursor(0, 3);
      lcd.print("Pressione OK");
      break;
      
    case STATE_SHOWING_POSITION:
      drawBigPosition(currentPosition, currentCamara);
      break;
      
    default:
      break;
  }
  
  updateStatusBar();
}

void updateStatusBar() {
  int bat = getBatteryPercentage();
  
  lcd.setCursor(14, 0);
  
  if (bat < BATTERY_LOW_THRESHOLD) {
    lcd.print("B!");
  } else {
    lcd.print("B:");
  }
  
  if (bat < 10) lcd.print(" ");
  if (bat < 100) lcd.print(" ");
  lcd.print(bat);
  lcd.print("%");
  
  lcd.setCursor(14, 1);
  lcd.print("W:");
  int wifi = getWiFiSignalQuality();
  if (wifi < 10) lcd.print(" ");
  if (wifi < 100) lcd.print(" ");
  lcd.print(wifi);
  lcd.print("%");
}

// ==================== FUNÇÕES DE BUZZER ====================
void beepStartup() {
  tone(BUZZER_PIN, 1000, 200);
  delay(250);
  tone(BUZZER_PIN, 1500, 200);
  delay(250);
  tone(BUZZER_PIN, 2000, 200);
  delay(250);
}

void beepSuccess() {
  tone(BUZZER_PIN, 1500, 300);
  delay(350);
  tone(BUZZER_PIN, 2000, 300);
  delay(350);
}

void beepNewPosition() {
  tone(BUZZER_PIN, 2000, 500);
  delay(600);
  tone(BUZZER_PIN, 2000, 500);
  delay(600);
  tone(BUZZER_PIN, 2000, 500);
  delay(600);
}

void beepButtonClick() {
  tone(BUZZER_PIN, 1800, 150);
  delay(200);
}

void beepError() {
  tone(BUZZER_PIN, 500, 500);
  delay(600);
  tone(BUZZER_PIN, 400, 500);
  delay(600);
}

// ==================== CONFIGURAÇÃO OTA ====================
void setupOTA() {
  ArduinoOTA.setHostname(OTA_HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.setPort(8266);
  
  ArduinoOTA.onStart([]() {
    String type;
    if (ArduinoOTA.getCommand() == U_FLASH) {
      type = "sketch";
    } else {
      type = "filesystem";
    }
    
    Serial.println("Iniciando atualização OTA: " + type);
    
    currentState = STATE_OTA_UPDATE;
    lcd.clear();
    lcd.setCursor(2, 1);
    lcd.print("ATUALIZANDO...");
    lcd.setCursor(4, 2);
    lcd.print("Aguarde...");
    
    tone(BUZZER_PIN, 2000, 200);
    delay(250);
  });
  
  ArduinoOTA.onEnd([]() {
    Serial.println("\nAtualização OTA concluída!");
    
    lcd.clear();
    lcd.setCursor(2, 1);
    lcd.print("ATUALIZACAO");
    lcd.setCursor(3, 2);
    lcd.print("CONCLUIDA!");
    
    beepSuccess();
    delay(1000);
  });
  
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    unsigned int percent = (progress / (total / 100));
    
    Serial.printf("Progresso: %u%%\r", percent);
    
    if (percent % 10 == 0) {
      lcd.setCursor(0, 3);
      lcd.print("Progresso: ");
      lcd.print(percent);
      lcd.print("%   ");
    }
  });
  
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("Erro[%u]: ", error);
    
    lcd.clear();
    lcd.setCursor(4, 1);
    lcd.print("ERRO OTA!");
    
    String errorMsg = "";
    if (error == OTA_AUTH_ERROR) {
      errorMsg = "Auth Failed";
    } else if (error == OTA_BEGIN_ERROR) {
      errorMsg = "Begin Failed";
    } else if (error == OTA_CONNECT_ERROR) {
      errorMsg = "Connect Failed";
    } else if (error == OTA_RECEIVE_ERROR) {
      errorMsg = "Receive Failed";
    } else if (error == OTA_END_ERROR) {
      errorMsg = "End Failed";
    }
    
    lcd.setCursor((20 - errorMsg.length()) / 2, 2);
    lcd.print(errorMsg);
    
    beepError();
    delay(3000);
    
    currentState = STATE_READY;
    updateDisplay();
  });
  
  ArduinoOTA.begin();
  
  Serial.println("OTA inicializado com sucesso!");
  Serial.println("Hostname: " + String(OTA_HOSTNAME));
  Serial.println("IP: " + WiFi.localIP().toString());
  Serial.println("Porta: 8266");
}

// ==================== FUNÇÃO DO BOTÃO ====================
void checkButton() {
  if (digitalRead(BUTTON_OK_PIN) == LOW && !buttonPressed) {
    if (millis() - lastButtonPress > DEBOUNCE_DELAY) {
      buttonPressed = true;
      lastButtonPress = millis();
      handleButtonPress();
    }
  } else if (digitalRead(BUTTON_OK_PIN) == HIGH) {
    buttonPressed = false;
  }
}

void handleButtonPress() {
  beepButtonClick();
  
  switch (currentState) {
    case STATE_SHOWING_POSITION:
      // Mostrar mensagem de finalização detalhada
      lcd.clear();
      lcd.setCursor(3, 0);
      lcd.print("FINALIZANDO...");
      lcd.setCursor(0, 1);
      lcd.print("Posicao: ");
      lcd.print(currentPosition);
      lcd.setCursor(0, 2);
      lcd.print("Camara: ");
      lcd.print(currentCamara);
      
      beepSuccess();
      delay(2000);
      
      // Finalizar posicionamento
      currentState = STATE_READY;
      notifyServerComplete();
      updateDisplay();
      Serial.println("Posicionamento finalizado: " + currentPosition + " C" + String(currentCamara));
      break;
      
    case STATE_READY:
      if (WiFi.status() == WL_CONNECTED) {
        requestLastPosition();
      } else {
        beepError();
        showMessage("ERRO", "WiFi Desconectado!");
        delay(2000);
        updateDisplay();
      }
      break;
      
    case STATE_REQUESTING:
    case STATE_RECEIVING:
    case STATE_OTA_UPDATE:
      break;
  }
}


// ==================== CONFIGURAÇÃO CORS ====================
void enableCORS() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type, Authorization");
  server.sendHeader("Access-Control-Max-Age", "3600");
}
// ==================== FUNÇÕES DE COMUNICAÇÃO ====================

void setupWebServer() {


  // ========== HANDLER PARA OPTIONS (PRE-FLIGHT) ==========
  server.on("/position", HTTP_OPTIONS, []() {
    enableCORS();
    server.send(204); // No Content
  });
  
  server.on("/config", HTTP_OPTIONS, []() {
    enableCORS();
    server.send(204);
  });
  
  server.on("/keepalive-webhook", HTTP_OPTIONS, []() {
    enableCORS();
    server.send(204);
  });
  
  server.on("/status", HTTP_OPTIONS, []() {
    enableCORS();
    server.send(204);
  });
  
  server.on("/cancel", HTTP_OPTIONS, []() {
    enableCORS();
    server.send(204);
  });


  server.on("/position", HTTP_POST, []() {
    enableCORS(); // Adicionar CORS
    if (server.hasArg("plain")) {
      StaticJsonDocument<200> doc;
      DeserializationError error = deserializeJson(doc, server.arg("plain"));
      
      if (!error) {
        String newPosition = doc["position"] | "";
        int newCamara = doc["camara"] | 1;
        
        if (newPosition.length() > 0) {
          currentState = STATE_RECEIVING;
          showMessage("RECEBENDO", "Nova Posicao...");
          delay(800);
          
          currentPosition = newPosition;
          currentCamara = newCamara;
          currentState = STATE_SHOWING_POSITION;
          beepNewPosition();
          updateDisplay();
          
          server.send(200, "application/json", "{\"status\":\"ok\",\"message\":\"Position received\"}");
          Serial.println("Nova posição recebida: " + currentPosition + " Câmara: " + String(currentCamara));
          return;
        }
      }
    }
    server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid data\"}");
  });
  
  server.on("/config", HTTP_POST, []() {
    enableCORS(); // Adicionar CORS
    if (server.hasArg("plain")) {
      StaticJsonDocument<200> doc;
      DeserializationError error = deserializeJson(doc, server.arg("plain"));
      
      if (!error) {
        String newServerURL = doc["server_url"] | "";
        if (newServerURL.length() > 0 && newServerURL.length() < MAX_SERVER_URL_LENGTH) {
          serverURL = newServerURL;
          
          // Salvar na EEPROM
          saveServerURL(serverURL);
          
          // Exibir notificação no LCD
          lcd.clear();
          lcd.setCursor(1, 0);
          lcd.print("SERVIDOR ATUALIZADO!");
          lcd.setCursor(0, 1);
          lcd.print("Nova URL:");
          lcd.setCursor(0, 2);
          
          // Exibir URL (truncar se for muito grande)
          String displayURL = serverURL;
          if (displayURL.startsWith("http://")) {
            displayURL = displayURL.substring(7);
          } else if (displayURL.startsWith("https://")) {
            displayURL = displayURL.substring(8);
          }
          
          if (displayURL.length() > 20) {
            lcd.print(displayURL.substring(0, 17) + "...");
          } else {
            lcd.print(displayURL);
          }
          
          lcd.setCursor(0, 3);
          lcd.print("Salvo na memoria!");
          
          beepSuccess();
          delay(3000);
          
          // Restaurar display anterior
          updateDisplay();
          
          server.send(200, "application/json", "{\"status\":\"ok\"}");
          Serial.println("Nova URL do servidor salva: " + serverURL);
          return;
        }
      }
    }
    server.send(400, "application/json", "{\"status\":\"error\"}");
  });
  
  server.on("/keepalive-webhook", HTTP_POST, []() {
    enableCORS();
    if (server.hasArg("plain")) {
      StaticJsonDocument<200> doc;
      DeserializationError error = deserializeJson(doc, server.arg("plain"));
      
      if (!error) {
        String newWebhookURL = doc["webhook_url"] | "";
        
        // Permitir vazio para resetar ao padrão
        if (newWebhookURL.length() == 0 || 
            (newWebhookURL.length() < MAX_KEEPALIVE_URL_LENGTH && 
             (newWebhookURL.startsWith("http://") || newWebhookURL.startsWith("https://")))) {
          
          keepAliveWebhookURL = newWebhookURL;
          saveKeepAliveWebhookURL(keepAliveWebhookURL);
          
          // Exibir notificação no LCD
          lcd.clear();
          lcd.setCursor(0, 0);
          lcd.print("WEBHOOK KEEP-ALIVE");
          lcd.setCursor(3, 1);
          
          if (newWebhookURL.length() == 0) {
            lcd.print("RESETADO!");
            lcd.setCursor(0, 2);
            lcd.print("Usando padrao");
          } else {
            lcd.print("ATUALIZADO!");
            lcd.setCursor(0, 2);
            
            // Exibir URL (truncar se for muito grande)
            String displayURL = newWebhookURL;
            if (displayURL.startsWith("http://")) {
              displayURL = displayURL.substring(7);
            } else if (displayURL.startsWith("https://")) {
              displayURL = displayURL.substring(8);
            }
            
            if (displayURL.length() > 20) {
              lcd.print(displayURL.substring(0, 17) + "...");
            } else {
              lcd.print(displayURL);
            }
          }
          
          lcd.setCursor(0, 3);
          lcd.print("Salvo na memoria!");
          
          beepSuccess();
          delay(3000);
          updateDisplay();
          
          server.send(200, "application/json", "{\"status\":\"ok\"}");
          Serial.println("Webhook keep-alive salvo: " + (newWebhookURL.length() > 0 ? newWebhookURL : "[padrão]"));
          return;
        }
      }
    }
    server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid webhook URL\"}");
  });
  
  server.on("/cancel", HTTP_POST, []() {
    enableCORS();
    
    // Limpar posição e voltar ao estado de espera
    currentPosition = "";
    currentCamara = 1;
    currentState = STATE_READY;
    
    // Exibir notificação no LCD
    lcd.clear();
    lcd.setCursor(3, 1);
    lcd.print("POSICIONAMENTO");
    lcd.setCursor(5, 2);
    lcd.print("CANCELADO!");
    
    beepError();
    delay(2000);
    updateDisplay();
    
    server.send(200, "application/json", "{\"status\":\"ok\",\"message\":\"Position cancelled\"}");
    Serial.println("Posicionamento cancelado - voltando ao estado de espera");
  });
  
  server.on("/status", HTTP_GET, []() {
    enableCORS(); // Adicionar CORS
    StaticJsonDocument<400> doc;
    doc["position"] = currentPosition;
    doc["camara"] = currentCamara;
    doc["state"] = currentState;
    doc["battery"] = getBatteryPercentage();
    doc["battery_voltage"] = getBatteryVoltage();
    doc["wifi_signal"] = getWiFiSignalQuality();
    doc["wifi_connected"] = WiFi.status() == WL_CONNECTED;
    doc["device_id"] = WiFi.macAddress();
    doc["ip"] = WiFi.localIP().toString();
    doc["hostname"] = OTA_HOSTNAME;
    doc["ip_server"] = serverURL;
    doc["keepalive_webhook"] = keepAliveWebhookURL.length() > 0 ? keepAliveWebhookURL : serverURL + "/keepalive";
    doc["ota_enabled"] = true;
    
    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
  });
  
  server.on("/", HTTP_GET, []() {
    enableCORS(); // Adicionar CORS
    String html = "<!DOCTYPE html><html><head>";
    html += "<meta charset='UTF-8'>";
    html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
    html += "<title>LCD Monitor</title>";
    html += "<style>";
    html += "body{font-family:Arial;margin:20px;background:#f0f0f0;}";
    html += ".container{max-width:600px;margin:auto;background:white;padding:20px;border-radius:10px;box-shadow:0 2px 10px rgba(0,0,0,0.1);}";
    html += "h1{color:#333;text-align:center;margin-bottom:30px;}";
    html += ".info{margin:10px 0;padding:10px;background:#f9f9f9;border-left:4px solid #4CAF50;border-radius:4px;}";
    html += ".label{font-weight:bold;color:#555;display:inline-block;width:180px;}";
    html += ".value{color:#333;}";
    html += ".battery{border-left-color:#FFA500;}";
    html += ".voltage{border-left-color:#2196F3;}";
    html += ".footer{text-align:center;margin-top:20px;color:#999;font-size:12px;}";
    html += "</style>";
    html += "<script>";
    html += "function updateData(){";
    html += "fetch('/status').then(r=>r.json()).then(d=>{";
    html += "document.getElementById('pos').innerText=d.position||'-';";
    html += "document.getElementById('camara').innerText=d.camara;";
    html += "document.getElementById('bat').innerText=d.battery+'%';";
    html += "document.getElementById('volt').innerText=d.battery_voltage.toFixed(2)+'V';";
    html += "document.getElementById('wifi').innerText=d.wifi_signal+'%';";
    html += "document.getElementById('uptime').innerText=Math.floor(d.timestamp/1000)+'s';";
    html += "}).catch(e=>console.error(e));";
    html += "}";
    html += "setInterval(updateData,2000);";
    html += "window.onload=updateData;";
    html += "</script>";
    html += "</head><body>";
    html += "<div class='container'>";
    html += "<h1>📟 LCD Monitor</h1>";
    html += "<div class='info'><span class='label'>Device ID:</span> <span class='value'>" + WiFi.macAddress() + "</span></div>";
    html += "<div class='info'><span class='label'>IP Local:</span> <span class='value'>" + WiFi.localIP().toString() + "</span></div>";
    html += "<div class='info'><span class='label'>Hostname:</span> <span class='value'>" + String(OTA_HOSTNAME) + "</span></div>";
    html += "<div class='info'><span class='label'>Servidor:</span> <span class='value'>" + serverURL + "</span></div>";
    html += "<div class='info'><span class='label'>Webhook Keep-Alive:</span> <span class='value'>" + (keepAliveWebhookURL.length() > 0 ? keepAliveWebhookURL : "Padrão") + "</span></div>";
    html += "<div class='info'><span class='label'>Posição Atual:</span> <span class='value' id='pos'>" + (currentPosition.length() > 0 ? currentPosition : "-") + "</span></div>";
    html += "<div class='info'><span class='label'>Câmara:</span> <span class='value' id='camara'>" + String(currentCamara) + "</span></div>";
    html += "<div class='info battery'><span class='label'>Bateria:</span> <span class='value' id='bat'>" + String(getBatteryPercentage()) + "%</span></div>";
    html += "<div class='info voltage'><span class='label'>Tensão (Calibração):</span> <span class='value' id='volt'>" + String(getBatteryVoltage(), 2) + "V</span></div>";
    html += "<div class='info'><span class='label'>Sinal WiFi:</span> <span class='value' id='wifi'>" + String(getWiFiSignalQuality()) + "%</span></div>";
    html += "<div class='info'><span class='label'>Uptime:</span> <span class='value' id='uptime'>" + String(millis()/1000) + "s</span></div>";
    html += "<div class='info'><span class='label'>OTA:</span> <span class='value'>✅ Habilitado</span></div>";
    html += "<div class='footer'>Atualização automática a cada 2s | v1.3.0</div>";
    html += "</div></body></html>";
    
    server.send(200, "text/html", html);
  });
  
  server.begin();
  Serial.println("Servidor web iniciado");
}

void requestLastPosition() {
  if (WiFi.status() != WL_CONNECTED) return;
  
  currentState = STATE_REQUESTING;
  showMessage("SOLICITANDO", "Ultima Posicao...");
  delay(500);

  HTTPClient http;
  String url = serverURL + "/api/lcd/get-position?device_id=" + WiFi.macAddress();
  
  Serial.println("Solicitando posição: " + url);
  
  http.begin(wifiClient, url);
  int httpCode = http.GET();
  
  if (httpCode == HTTP_CODE_OK) {
    String payload = http.getString();
    StaticJsonDocument<200> doc;
    DeserializationError error = deserializeJson(doc, payload);
    
    if (!error) {
      String newPosition = doc["position"] | "";
      int newCamara = doc["camara"] | 1;
      
      if (newPosition.length() > 0) {
        currentState = STATE_RECEIVING;
        showMessage("RECEBENDO", "Posicao...");
        delay(500);
        
        currentPosition = newPosition;
        currentCamara = newCamara;
        currentState = STATE_SHOWING_POSITION;
        beepNewPosition();
        updateDisplay();
        Serial.println("Posição recebida: " + currentPosition + " Câmara: " + String(currentCamara));
      } else {
        currentState = STATE_READY;
        showMessage("SERVIDOR", "Sem posicao");
        delay(1500);
        updateDisplay();
      }
    } else {
      currentState = STATE_READY;
      showMessage("ERRO", "Resposta invalida");
      delay(1500);
      updateDisplay();
    }
  } else {
    currentState = STATE_READY;
    showMessage("ERRO", "Servidor offline");
    beepError();
    delay(1500);
    updateDisplay();
  }
  
  http.end();
}

// ==================== NOTIFICAR SERVIDOR SIMPLIFICADO ====================

void notifyServerComplete() {
  // Verificar conexão WiFi
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("❌ Erro: WiFi desconectado");
    showErrorSimple("WiFi desconectado", 0);
    return;
  }
  
  // Mostrar mensagem de envio
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("ENVIANDO DADOS AO");
  lcd.setCursor(5, 1);
  lcd.print("SERVIDOR...");
  lcd.setCursor(0, 2);
  lcd.print("Pos: ");
  lcd.print(currentPosition);
  lcd.print(" Camara: ");
  lcd.print(currentCamara);
  
  HTTPClient http;
  String url = serverURL + "/api/lcd/complete";
  
  Serial.println("Enviando notificação para: " + url);
  
  http.begin(wifiClient, url);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(10000); // Timeout de 10 segundos
  
  StaticJsonDocument<300> doc;
  doc["device_id"] = WiFi.macAddress();
  doc["position"] = currentPosition;
  doc["camara"] = currentCamara;
  doc["timestamp"] = millis();
  doc["battery"] = getBatteryPercentage();
  doc["wifi_signal"] = getWiFiSignalQuality();
  
  String requestBody;
  serializeJson(doc, requestBody);
  
  Serial.println("Dados: " + requestBody);
  
  int httpCode = http.POST(requestBody);
  
  // Processar resposta
  if (httpCode == HTTP_CODE_OK) {
    // ✅ SUCESSO
    Serial.println("✅ Servidor confirmou!");
    
    lcd.clear();
    lcd.setCursor(4, 1);
    lcd.print("CONFIRMADO!");
    lcd.setCursor(3, 2);
    lcd.print("Servidor OK");
    
    beepSuccess();
    delay(1500);
    
  } else if (httpCode > 0) {
    // ⚠️ ERRO HTTP (servidor respondeu com erro)
    Serial.print("⚠️ Erro HTTP: ");
    Serial.println(httpCode);
    showErrorSimple("Erro servidor", httpCode);
    
  } else {
    // ❌ FALHA NA CONEXÃO (servidor não respondeu)
    Serial.print("❌ Falha conexão: ");
    Serial.println(http.errorToString(httpCode));
    showErrorSimple("Servidor offline", 0);
  }
  
  http.end();
}

// ==================== KEEP-ALIVE NÃO BLOQUEANTE ====================

void sendKeepAlive() {
  // Verificar se WiFi está conectado
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("⏭️ Keep-alive ignorado: WiFi desconectado");
    return;
  }
  
  // Não enviar durante OTA
  if (currentState == STATE_OTA_UPDATE) {
    Serial.println("⏭️ Keep-alive ignorado: OTA em andamento");
    return;
  }
  
  Serial.println("📡 Enviando keep-alive...");
  
  HTTPClient http;
  // Usar webhook configurado ou padrão serverURL/keepalive
  String url = keepAliveWebhookURL.length() > 0 ? keepAliveWebhookURL : serverURL + "/keepalive";
  
  http.begin(wifiClient, url);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(5000); // Timeout curto para não bloquear
  
  // Montar JSON com os mesmos dados do /status
  StaticJsonDocument<400> doc;
  doc["device_id"] = WiFi.macAddress();
  doc["position"] = currentPosition;
  doc["camara"] = currentCamara;
  doc["state"] = currentState;
  doc["battery"] = getBatteryPercentage();
  doc["battery_voltage"] = getBatteryVoltage();
  doc["wifi_signal"] = getWiFiSignalQuality();
  doc["wifi_connected"] = true;
  doc["ip"] = WiFi.localIP().toString();
  doc["hostname"] = OTA_HOSTNAME;
  doc["timestamp"] = millis();
  doc["uptime"] = millis() / 1000; // em segundos
  
  String requestBody;
  serializeJson(doc, requestBody);
  
  // Enviar POST de forma não bloqueante
  int httpCode = http.POST(requestBody);
  
  if (httpCode == HTTP_CODE_OK) {
    Serial.println("✅ Keep-alive: OK");
  } else if (httpCode > 0) {
    Serial.print("⚠️ Keep-alive: HTTP ");
    Serial.println(httpCode);
  } else {
    Serial.print("❌ Keep-alive: Falha - ");
    Serial.println(http.errorToString(httpCode));
  }
  
  http.end();
}

// ==================== MENSAGEM DE ERRO SIMPLIFICADA ====================

void showErrorSimple(String errorMsg, int statusCode) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("!!! ATENCAO !!!");
  lcd.setCursor(0, 1);
  lcd.print("FALHOU: ");
  lcd.print(errorMsg);
  
  if (statusCode > 0) {
    lcd.setCursor(0, 2);
    lcd.print("Codigo: ");
    lcd.print(statusCode);
  }
  
  lcd.setCursor(0, 3);
  lcd.print("Pos:");
  lcd.print(currentPosition);
  lcd.print(" CAM:");
  lcd.print(currentCamara);
  
  // Beeps de erro
  for (int i = 0; i < 3; i++) {
    tone(BUZZER_PIN, 800, 300);
    delay(400);
  }
  
  delay(3000);
  
  // Tela de confirmação
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("DAR ENTRADA MANUAL");
  lcd.setCursor(0, 1);
  lcd.print("Pos: ");
  lcd.print(currentPosition);
  lcd.print(" Camara: ");
  lcd.print(currentCamara);
  lcd.setCursor(0, 3);
  lcd.print("Pres. OK p/continuar");
  
  // Aguardar confirmação
  waitForButtonConfirmation();
}

void waitForButtonConfirmation() {
  // Aguardar botão OK
  bool waiting = true;
  unsigned long startWait = millis();
  
  while (waiting) {
    if (digitalRead(BUTTON_OK_PIN) == LOW) {
      delay(DEBOUNCE_DELAY);
      if (digitalRead(BUTTON_OK_PIN) == LOW) {
        beepButtonClick();
        waiting = false;
      }
    }
    
    // Timeout de 60 segundos (continua automaticamente)
    if (millis() - startWait > 60000) {
      Serial.println("Timeout: Continuando automaticamente");
      beepError();
      waiting = false;
    }
    
    delay(50);
  }
  
  // Aguardar soltar o botão
  while (digitalRead(BUTTON_OK_PIN) == LOW) {
    delay(50);
  }
}

// ==================== FUNÇÕES DE BATERIA ====================
float getBatteryVoltage() {
  // Coletar múltiplas amostras para média mais precisa
  unsigned long sum = 0;
  int validSamples = 0;
  
  for (int i = 0; i < BATTERY_SAMPLE_COUNT; i++) {
    int reading = analogRead(BATTERY_PIN);
    
    // Filtrar leituras obviamente inválidas (ruído extremo)
    if (reading >= 0 && reading <= ADC_MAX_VALUE) {
      sum += reading;
      validSamples++;
    }
    
    delayMicroseconds(100); // Pequeno delay entre amostras
  }
  
  // Calcular média das amostras válidas
  if (validSamples == 0) {
    validSamples = 1; // Evitar divisão por zero
  }
  float adcValue = (float)sum / (float)validSamples;
  
  // Converter ADC para tensão
  float voltage = (adcValue / ADC_MAX_VALUE) * 3.3;
  float batteryVoltage = voltage / VOLTAGE_DIVIDER_RATIO;
  
  // Aplicar filtro EMA (Exponential Moving Average) para suavizar
  if (!batteryFilterInitialized) {
    // Primeira leitura: inicializar filtro
    batteryVoltageFiltered = batteryVoltage;
    batteryFilterInitialized = true;
  } else {
    // Aplicar filtro EMA: novo_valor = alpha * leitura + (1 - alpha) * valor_anterior
    batteryVoltageFiltered = (BATTERY_EMA_ALPHA * batteryVoltage) + 
                             ((1.0 - BATTERY_EMA_ALPHA) * batteryVoltageFiltered);
  }
  
  // Retornar tensão real filtrada SEM limitação (para calibração)
  return batteryVoltageFiltered;
}

int getBatteryPercentage() {
  float voltage = getBatteryVoltage();
  
  // Limitar tensão apenas para cálculo de porcentagem
  float voltageForCalc = voltage;
  if (voltageForCalc < BATTERY_MIN_VOLTAGE) voltageForCalc = BATTERY_MIN_VOLTAGE;
  if (voltageForCalc > BATTERY_MAX_VOLTAGE) voltageForCalc = BATTERY_MAX_VOLTAGE;
  
  // Calcular porcentagem com tensão limitada
  float percentage = ((voltageForCalc - BATTERY_MIN_VOLTAGE) / (BATTERY_MAX_VOLTAGE - BATTERY_MIN_VOLTAGE)) * 100.0;
  
  if (percentage > 100) percentage = 100;
  if (percentage < 0) percentage = 0;
  
  return (int)percentage;
}

void checkBatteryLevel() {
  int batteryPercent = getBatteryPercentage();
  
  if (batteryPercent < BATTERY_LOW_THRESHOLD) {
    if (millis() - lastBatteryAlert > BATTERY_ALERT_INTERVAL) {
      lastBatteryAlert = millis();
      batteryLowAlert(batteryPercent);
    }
  } else {
    batteryAlertShown = false;
  }
}

void batteryLowAlert(int percentage) {
  Serial.println("⚠️ ALERTA: Bateria Baixa! " + String(percentage) + "%");
  
  lcd.clear();
  lcd.setCursor(2, 0);
  lcd.print("!!! ATENCAO !!!");
  lcd.setCursor(3, 1);
  lcd.print("BATERIA BAIXA");
  lcd.setCursor(7, 2);
  lcd.print(percentage);
  lcd.print("%");
  lcd.setCursor(2, 3);
  lcd.print("Recarregue logo!");
  
  for (int i = 0; i < 3; i++) {
    tone(BUZZER_PIN, 800, 200);
    delay(300);
  }
  
  delay(2000);
  updateDisplay();
  batteryAlertShown = true;
}

int getWiFiSignalQuality() {
  if (WiFi.status() != WL_CONNECTED) return 0;
  
  int rssi = WiFi.RSSI();
  int quality = 0;
  
  if (rssi <= -100) {
    quality = 0;
  } else if (rssi >= -50) {
    quality = 100;
  } else {
    quality = 2 * (rssi + 100);
  }
  
  return quality;
}