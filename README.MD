# 📟 Sistema de Indicação de Posições LCD Portátil

Sistema portátil baseado em ESP8266 para exibição de posições em display LCD 20x4 com comunicação WiFi para ambientes industriais.

![License](https://img.shields.io/badge/license-MIT-blue.svg)
![Version](https://img.shields.io/badge/version-1.3.0-green.svg)
![ESP8266](https://img.shields.io/badge/ESP8266-compatible-orange.svg)

## 📋 Índice

- [Sobre o Projeto](#sobre-o-projeto)
- [Características](#características)
- [Hardware Necessário](#hardware-necessário)
- [Esquema de Conexão](#esquema-de-conexão)
- [Instalação](#instalação)
- [Configuração](#configuração)
- [API Endpoints](#api-endpoints)
- [Estrutura do Projeto](#estrutura-do-projeto)
- [Uso](#uso)
- [Troubleshooting](#troubleshooting)
- [Contribuindo](#contribuindo)
- [Licença](#licença)

## 🎯 Sobre o Projeto

Sistema desenvolvido para facilitar o posicionamento de operadores em túneis de produção, exibindo informações de localização em tempo real através de um display LCD portátil com bateria.

### Funcionalidades Principais

- ✅ Display LCD 20x4 com números grandes e legíveis
- ✅ Comunicação WiFi com servidor central
- ✅ Atualização OTA (Over-The-Air) via WiFi
- ✅ Monitoramento de bateria com alertas
- ✅ Indicador de qualidade WiFi
- ✅ Feedback sonoro (buzzer)
- ✅ Portal de configuração WiFi
- ✅ Tratamento robusto de erros
- ✅ Interface web para status
- ✅ **Keep-alive automático a cada 10s**
- ✅ **Webhook configurável para keep-alive**
- ✅ **Persistência de configuração do servidor (EEPROM)**
- ✅ **Filtro avançado de bateria com EMA (Exponential Moving Average)**

## 🚀 Características

### Interface do Usuário

┌────────────────────────┐
│CAMARA: 1 B:87% │ ← Câmara + Bateria
│ ███ ███ W:72% │ ← Posição + WiFi
│A-███ ███ │ ← Número grande
│ OK=Finalizar │ ← Ação
└────────────────────────┘

### Estados do Sistema

- **READY**: Pronto para nova posição
- **REQUESTING**: Solicitando posição do servidor
- **RECEIVING**: Recebendo dados
- **SHOWING_POSITION**: Exibindo posição atual
- **OTA_UPDATE**: Atualizando firmware

### Alertas

- 🔋 **Bateria baixa** (<25%): Alerta visual e sonoro
- 📡 **WiFi fraco**: Indicador em tempo real
- ⚠️ **Servidor offline**: Instruções para entrada manual
- 🔴 **Erros HTTP**: Códigos de status exibidos

## 🛠️ Hardware Necessário

### Componentes

| Componente | Especificação                    | Quantidade |
| ---------- | -------------------------------- | ---------- |
| ESP8266    | NodeMCU v1.0 ou similar          | 1          |
| LCD 20x4   | Com módulo I2C (PCF8574)         | 1          |
| Buzzer     | Ativo 5V                         | 1          |
| Botão      | Push button (normalmente aberto) | 1          |
| Bateria    | 2x 18650 (7.4V nominal)          | 2          |
| Regulador  | Step-down 5V 3A                  | 1          |
| Resistores | 70kΩ e 10kΩ (divisor tensão)     | 2          |

### Pinagem ESP8266

ESP8266 NodeMCU → Componente ───────────────────────────────── D1 (GPIO5) → LCD SCL D2
(GPIO4) → LCD SDA D5
(GPIO14) → Buzzer D6
(GPIO12) → Botão OK
A0 → Sensor Bateria 3.3V/5V → VCC Componentes GND → GND Comum

## 🔌 Esquema de Conexão

### LCD I2C

ESP8266 → LCD I2C ─────────────────
D2 (GPIO4) → SDA
D1 (GPIO5) → SCL
5V → VCC
GND → GND

### Sensor de Bateria (Divisor de Tensão)

Bateria(+) ──┬─── 70kΩ ─────┬─── A0 (ESP8266)
│ VCC(8V) 10kΩ │ GND

### Buzzer e Botão

D5 (GPIO14) ─── Buzzer(+) ─── GND D6 (GPIO12) ─── Botão ─── GND (com pull-up interno)

## 📦 Instalação

### 1. Arduino IDE

Instale as bibliotecas necessárias via **Library Manager**:

- **ESP8266WiFi** (incluída no core ESP8266)
- **WiFiManager** by tzapu (v2.0.16-rc.2+)
- **LiquidCrystal_I2C** by Frank de Brabander (v1.1.2+)
- **ArduinoJson** by Benoit Blanchon (v6.21.3+)
- **ESP8266HTTPClient** (incluída no core)
- **ArduinoOTA** (incluída no core)
- **EEPROM** (incluída no core ESP8266)

### 2. Configurar ESP8266 Core

File → Preferences → Additional Board Manager URLs
Adicione:
http://arduino.esp8266.com/stable/package_esp8266com_index.json
Instale via **Tools → Board → Boards Manager**:
Buscar: esp8266 Instalar: ESP8266 by ESP8266 Community (v3.1.2+)

Code

### 3. Configurações de Upload

Tools → Board → ESP8266 Boards → NodeMCU 1.0 (ESP-12E Module) Tools → Upload Speed → 115200 Tools → CPU Frequency → 80 MHz Tools → Flash Size → 4MB (FS:2MB OTA:~1019KB)

Code

### 4. Clonar Repositório

git clone https://github.com/Talis-dev/LCD-portable-position-system.git
cd LCD-portable-position-system

LCD_portable/
├── LCD_portable.ino # Arquivo principal
├── BigChars.ino # Definição de caracteres customizados
└── BigCharsFunctions.ino # Funções de renderização números grandes

### 6. Compilar e Upload

Abra LCD_portable.ino no Arduino IDE
Conecte o ESP8266 via USB
Selecione a porta COM correta
Clique em Upload (Ctrl+U)
⚙️ Configuração
Primeira Inicialização
O dispositivo criará um Access Point: LCD_MONITOR
Conecte-se a esta rede WiFi
Abra o navegador em: http://192.168.4.1
Configure suas credenciais WiFi
O dispositivo reiniciará e conectará automaticamente
Reset WiFi
Ao ligar o dispositivo:

Segure o botão OK por 5 segundos
O display mostrará: "Resetando WiFi..."
As configurações serão apagadas
O dispositivo reiniciará em modo AP

### Configuração do Servidor

**Padrão inicial** (editável no código):

```cpp
String serverURL = "http://192.168.1.100:3000";
```

**Via API** (após conectado):

```bash
curl -X POST http://IP_DO_ESP/config \
  -H "Content-Type: application/json" \
  -d '{"server_url":"http://seu-servidor:3000"}'
```

> 💾 **Persistência automática**: A URL configurada via API é salva na EEPROM e carregada automaticamente nas próximas inicializações.

**Feedback visual**: Ao atualizar o servidor via API, o LCD exibe:

```
SERVIDOR ATUALIZADO!
Nova URL:
192.168.1.100:3000
Salvo na memoria!
```

OTA (Atualização via WiFi)
Via Arduino IDE:
Tools → Port → Selecione "LCD_MONITOR at IP"
Sketch → Upload (Ctrl+U)
Digite a senha: admin123
Aguarde a atualização

Alterar Senha OTA:
#define OTA_PASSWORD "sua_senha_aqui"

### 🌐 API Endpoints

#### Endpoints do ESP8266 (Recebe comandos)

**Receber Nova Posição**

```http
POST /position
Content-Type: application/json
```

**Request:**

```json
{
  "position": "A-5",
  "camara": 1
}
```

**Response:**

```json
{
  "status": "ok",
  "message": "Position received"
}
```

**Configurar URL do Servidor**

```http
POST /config
Content-Type: application/json
```

**Request:**

```json
{
  "server_url": "http://192.168.1.100:3000"
}
```

**Response:**

```json
{
  "status": "ok"
}
```

**Status do Dispositivo**

```http
GET /status
```

**Response:**

```json
{
  "position": "A-5",
  "camara": 1,
  "state": 1,
  "battery": 87,
  "battery_voltage": 7.6,
  "wifi_signal": 72,
  "wifi_connected": true,
  "device_id": "AA:BB:CC:DD:EE:FF",
  "ip": "192.168.1.150",
  "hostname": "LCD_MONITOR",
  "ip_server": "http://192.168.1.100:3000",
  "keepalive_webhook": "http://192.168.1.100:3000/keepalive",
  "ota_enabled": true
}
```

Configurar Webhook Keep-Alive

**POST /keepalive-webhook**

```json
{
  "webhook_url": "https://webhook.site/seu-endpoint"
}
```

**Resetar para padrão (usar serverURL/keepalive):**

```json
{
  "webhook_url": ""
}
```

**Resposta:**

```json
{
  "status": "ok"
}
```

> 💾 **Persistente**: O webhook é salvo na EEPROM e carregado automaticamente.  
> 🔔 **Notificação visual**: LCD mostra confirmação ao configurar.  
> 🎯 **Flexível**: Permite usar webhooks externos (Discord, Slack, webhook.site, etc.)

**Cancelar Posicionamento**

**POST /cancel**

Cancela o posicionamento atual e volta o dispositivo ao estado de espera (WAITING).

**Request:**

```json
{}
```

**Response:**

```json
{
  "status": "ok",
  "message": "Position cancelled"
}
```

> ⚠️ **Efeito**: Limpa `currentPosition` e `currentCamara`, volta para `STATE_WAITING`.  
> 🔔 **Notificação**: LCD exibe "POSICIONAMENTO CANCELADO!" por 2 segundos.  
> 📡 **Uso**: Permite servidor cancelar tarefas remotamente.

---

#### Endpoints do Servidor (Chamados pelo ESP8266)

**Solicitar Última Posição**

O ESP8266 chama este endpoint ao pressionar o botão OK no estado READY.

```http
GET http://seu-servidor:3000/get_position?device_id=AA:BB:CC:DD:EE:FF
```

**Response esperada:**

```json
{
  "position": "A-5",
  "camara": 1
}
```

> 📝 Se não houver posição, retorne `position` vazio:

```json
{
  "position": "",
  "camara": 1
}
```

**Exemplo (Node.js/Express):**

```javascript
app.get("/get_position", (req, res) => {
  const { device_id } = req.query;

  // Buscar última posição não atendida no banco
  const position = getNextPosition(device_id);

  if (position) {
    res.json({
      position: position.code, // Ex: "A-5"
      camara: position.camera, // Ex: 1
    });
  } else {
    res.json({
      position: "",
      camara: 1,
    });
  }
});
```

**Confirmar Finalização**

O ESP8266 chama este endpoint ao pressionar OK após posicionamento.

```http
POST http://seu-servidor:3000/complete
Content-Type: application/json
```

**Request enviado pelo ESP:**

```json
{
  "device_id": "AA:BB:CC:DD:EE:FF",
  "position": "A-5",
  "camara": 1,
  "timestamp": 123456
}
```

**Response esperada:**

```json
{
  "status": "ok"
}
```

**Exemplo (Node.js/Express):**

```javascript
app.post("/complete", (req, res) => {
  const { device_id, position, camara, timestamp } = req.body;

  console.log(
    `✅ Posicionamento completo: ${device_id} | ${position} | C${camara}`
  );

  // Marcar posição como concluída no banco
  markPositionComplete(device_id, position, camara, timestamp);

  res.json({ status: "ok" });
});
```

> ⚠️ **Importante**: Se o servidor não responder ou retornar erro, o ESP8266 exibirá instruções para entrada manual no LCD.

---

**Keep-Alive (Automático)**

O dispositivo envia automaticamente dados de status a cada 10 segundos.

**Endpoint do Servidor:**

```
POST http://seu-servidor:3000/keepalive
Content-Type: application/json
```

**Payload enviado pelo ESP8266:**

```json
{
  "device_id": "AA:BB:CC:DD:EE:FF",
  "position": "A-5",
  "camara": 1,
  "state": 1,
  "battery": 87,
  "battery_voltage": 7.6,
  "wifi_signal": 72,
  "wifi_connected": true,
  "ip": "192.168.1.150",
  "hostname": "LCD_MONITOR",
  "timestamp": 123456,
  "uptime": 123
}
```

**Resposta esperada do servidor:**

```json
{
  "status": "ok"
}
```

**Exemplo de implementação (Node.js/Express):**

```javascript
app.post("/keepalive", (req, res) => {
  const { device_id, position, battery, uptime } = req.body;

  console.log(
    `📡 Keep-alive: ${device_id} | Pos: ${position} | Bat: ${battery}% | Uptime: ${uptime}s`
  );

  // Atualizar status no banco de dados
  updateDeviceStatus(device_id, req.body);

  res.json({ status: "ok" });
});
```

> 📡 **Não bloqueante**: O keep-alive não interrompe outras operações e possui timeout de 5s.  
> ⏭️ **Inteligente**: Não envia durante OTA ou se WiFi estiver desconectado.  
> 🔁 **Intervalo**: 10 segundos (configurável via `KEEP_ALIVE_INTERVAL`)  
> 🔗 **Webhook configurável**: Use o endpoint `/keepalive-webhook` para definir URL personalizada

Página Web

**GET /**

Interface web interativa com **atualização automática a cada 2 segundos**:

```
📟 LCD Monitor

Device ID: C8:C9:A3:54:F9:9A
IP Local: 192.168.3.246
Hostname: LCD_MONITOR
Servidor: http://192.168.3.200:3000
Webhook Keep-Alive: Padrão (ou URL configurada)
Posição Atual: A-12
Câmara: 1
Bateria: 97% (atualiza em tempo real)
Tensão (Calibração): 7.85V (atualiza em tempo real)
Sinal WiFi: 100% (atualiza em tempo real)
Uptime: 3456s (atualiza em tempo real)
OTA: ✅ Habilitado

Atualização automática a cada 2s | v1.3.0
```

> 🔄 **Atualização automática**: Busca `/status` via JavaScript a cada 2s  
> 🔋 **Tensão em tempo real**: Útil para calibração do divisor de tensão  
> 📊 **Monitoramento completo**: Todos os dados do dispositivo em uma página

### 📁 Estrutura do Projeto

LCD_portable/
│
├── LCD_portable.ino # Código principal
│ ├── Setup e Loop
│ ├── WiFi Manager
│ ├── OTA
│ ├── Web Server
│ ├── Tratamento de botões
│ └── Monitoramento bateria/WiFi
│
├── BigChars.ino # Caracteres customizados
│ ├── Segmentos LCD (8 chars)
│ └── initBigChars()
│
└── BigCharsFunctions.ino # Renderização
├── Números 0-9 (grandes)
├── printBigNumber()
└── drawBigPosition()

### 💡 Uso

Fluxo Normal
Ligar dispositivo → Mostra splash screen
Conecta WiFi → Solicita última posição
Recebe posição → Exibe "A-5" com números grandes
Operador posiciona → Realiza trabalho
Pressiona OK → Envia confirmação ao servidor
Aguarda nova posição → Volta ao estado READY
Tratamento de Erros
Servidor Offline

1. ENVIANDO DADOS AO
   SERVIDOR...
   Pos: A-5 Camara: 1

2. !!! ATENCAO !!!
   FALHOU: Servidor offline
   Pos:A-5 CAM:1

3. DAR ENTRADA MANUAL
   Pos: A-5 Camara: 1
   Pres. OK p/continuar

   WiFi Desconectado
   Sistema tenta reconectar automaticamente a cada 30s
   Alertas visuais e sonoros
   Instruções para entrada manual
   Bateria Baixa (<25%)

!!! ATENCAO !!!
BATERIA BAIXA
23%
Recarregue logo!

### 🔧 Troubleshooting

LCD não acende
✅ Verifique alimentação 5V
✅ Ajuste potenciômetro de contraste no módulo I2C
✅ Confirme endereço I2C (0x27 ou 0x3F)
WiFi não conecta
✅ Reset configurações: Segure OK por 5s ao ligar
✅ Verifique SSID e senha
✅ Aproxime do roteador
Números não aparecem
✅ Confirme que initBigChars() foi chamado no setup
✅ Verifique arquivos BigChars.ino e BigCharsFunctions.ino
Erro ao fazer upload OTA
✅ Confirme que está na mesma rede WiFi
✅ Verifique senha OTA (padrão: admin123)
✅ Tente via cabo USB se persistir
Bateria mostra 0% sempre
✅ Verifique divisor de tensão (70kΩ + 10kΩ)
✅ Confirme conexão no pino A0
✅ Botão on/off Desligado e CPU alimentada pelo usb
✅ Ajuste constantes no código se necessário
Bateria oscila muito no display
✅ Sistema usa filtro EMA com 50 amostras - oscilações são normais se houver variação real de carga
✅ Ajuste `BATTERY_EMA_ALPHA` (0.05-0.3) para maior/menor suavização
✅ Verifique `battery_voltage` na API `/status` para tensão real filtrada
✅ Use a tensão real para calibrar o divisor de tensão

🤝 Contribuindo
Contribuições são bem-vindas! Para contribuir:

Fork o projeto
Crie uma branch para sua feature (git checkout -b feature/MinhaFeature)
Commit suas mudanças (git commit -m 'Adiciona MinhaFeature')
Push para a branch (git push origin feature/MinhaFeature)
Abra um Pull Request

📝 Changelog

### v1.3.0 (2025-10-22)

✨ **Webhook configurável e interface web aprimorada**

- 🔗 Endpoint `/keepalive-webhook` para configurar URL personalizada
- 💾 Persistência do webhook em EEPROM (endereço separado)
- 🎯 Suporte para webhooks externos (Discord, Slack, webhook.site, etc.)
- 🔔 Notificação visual no LCD ao configurar webhook
- 🔄 Permite resetar ao padrão (serverURL/keepalive)
- 📡 Webhook exibido no endpoint `/status`
- 🌐 **Interface web com atualização automática a cada 2s**
- 🔋 **Tensão da bateria em tempo real na página web (útil para calibração)**
- 📊 Novos campos: servidor, webhook, uptime
- 🎨 Visual aprimorado com cores diferentes para bateria e tensão

### v1.2.0 (2025-10-22)

✨ **Melhorias de estabilidade**

- 🔋 Sistema avançado de leitura de bateria com filtro EMA
- 📊 Coleta de 50 amostras por leitura para maior precisão
- 🎯 Suavização de oscilações do ADC (alpha = 0.1)
- 📈 Tensão real sem limitação na API para calibração precisa
- ⚡ Otimização de delays (delayMicroseconds para não bloquear)

### v1.1.0 (2025-10-22)

✨ **Novas funcionalidades**

- 💾 Persistência de configuração do servidor em EEPROM
- 📡 Keep-alive automático não bloqueante (10s)
- 🔔 Notificação visual ao atualizar servidor
- 🔄 Carregamento automático do IP salvo na inicialização

### v1.0.0 (2025-10-16)

✨ Primeira versão estável

- ✅ Display LCD 20x4 com números grandes
- ✅ WiFi Manager integrado
- ✅ OTA habilitado
- ✅ Monitoramento de bateria
- ✅ Tratamento robusto de erros
- ✅ API REST completa
  📄 Licença
  Este projeto está sob a licença MIT. Veja o arquivo LICENSE para mais detalhes.

👤 Autor
Talis-dev

GitHub: @Talis-dev
🙏 Agradecimentos
Comunidade ESP8266
Biblioteca WiFiManager by tzapu
Biblioteca LiquidCrystal_I2C by Frank de Brabander
Inspiração em projetos industriais de posicionamento

⭐ Se este projeto foi útil, deixe uma estrela!

Desenvolvido com ❤️ para aplicações industriais

## 📄 Arquivo LICENSE

MIT License

Copyright (c) 2025 Talis-dev

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
