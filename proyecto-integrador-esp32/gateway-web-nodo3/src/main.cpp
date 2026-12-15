#include <Arduino.h>
#include <Network.h>
#include <WiFi.h>
#include <WebServer.h>
#include "EnlaceLoRa.h"
#include "MonitorOLED.h"

// === 1. CONFIGURACIÓN DEL PUNTO DE ACCESO PROPIO (AP) ===
const char* AP_SSID = "Invernadero_SCADA";
const char* AP_PASS = "12345678"; // Mínimo 8 caracteres para WPA2

// === 2. PINES DEL MÓDULO LORA DX-LR30-900M22S (SX1262) ===
#define LORA_CS    5   // NSS
#define LORA_DIO1  33  // DIO1
#define LORA_RST   14  // NRST
#define LORA_BUSY  32  // BUSY
#define LORA_RXEN  26  // RXEN
#define LORA_TXEN  27  // TXEN

// === 3. OLED INTEGRADA (SDA=21, SCL=22) ===
#define OLED_SDA 21
#define OLED_SCL 22

EnlaceLoRa loraGateway;
MonitorOLED oled(OLED_SDA, OLED_SCL);
WebServer   server(80);

PaqueteTelemetria datosInvernadero = {0.0, 0.0, 0.0, 0, 0, 30, false, false};
bool loraOk = false;
String ipActual = "192.168.4.1";
float ultimoRSSI = 0.0;
float ultimoSNR  = 0.0;
unsigned long ultimaRecepcionMs = 0;

// Interfaz Gráfica Web SCADA
const char PAGINA_WEB[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Invernadero IoT - Gateway LoRa</title>
  <style>
    body { font-family: system-ui, sans-serif; background: #0f172a; color: #f1f5f9; margin: 0; padding: 20px; }
    h1 { color: #38bdf8; text-align: center; margin-bottom: 4px; }
    .sub { text-align: center; color: #94a3b8; font-size: 0.9rem; margin-bottom: 24px; }
    .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(230px, 1fr)); gap: 16px; max-width: 960px; margin: auto; }
    .card { background: #1e293b; border-radius: 12px; padding: 18px; border: 1px solid #334155; }
    .card h3 { margin: 0 0 8px 0; font-size: 0.95rem; color: #94a3b8; }
    .val { font-size: 2rem; font-weight: 700; color: #4ade80; }
    .alerta { color: #f87171 !important; }
    label { display: block; margin-top: 12px; font-size: 0.9rem; }
    input[type=range], select { width: 100%; margin-top: 6px; padding: 6px; border-radius: 6px; background: #0f172a; color: #fff; border: 1px solid #475569; }
    button { background: #0284c7; color: #fff; border: none; padding: 11px; border-radius: 8px; cursor: pointer; margin-top: 14px; width: 100%; font-weight: 600; }
    button:hover { background: #0369a1; }
  </style>
</head>
<body>
  <h1>SCADA Invernadero Inteligente</h1>
  <div class="sub" id="enlace">Esperando trama LoRa 915 MHz desde Nodo Puente...</div>

  <div class="grid">
    <div class="card"><h3>Temperatura Aire (DHT11)</h3><div id="temp" class="val">-- °C</div></div>
    <div class="card"><h3>Humedad Relativa (DHT11)</h3><div id="huma" class="val">-- %</div></div>
    <div class="card"><h3>Humedad Suelo (Capacitivo)</h3><div id="hums" class="val">-- %</div><small id="umbAct">Umbral: --%</small></div>
    <div class="card"><h3>Luz LDR / Luminaria PWM</h3><div id="luz" class="val">-- %</div></div>
    <div class="card"><h3>Sistema de Riego</h3><div id="riego" class="val">--</div></div>

    <div class="card">
      <h3>Control Remoto vía LoRa</h3>
      <label>Umbral Riego Suelo: <strong id="uTxt">30</strong>%</label>
      <input type="range" id="umbral" min="0" max="100" value="30" oninput="uTxt.innerText=this.value">

      <label>Luminaria PWM (-1 = Auto): <strong id="pTxt">-1</strong></label>
      <input type="range" id="pwm" min="-1" max="100" value="-1" oninput="pTxt.innerText=this.value">

      <label>Modo Bomba Riego:</label>
      <select id="bomba">
        <option value="-1">Automático (por sensor)</option>
        <option value="1">Manual: ENCENDIDA</option>
        <option value="0">Manual: APAGADA</option>
      </select>

      <button onclick="enviarComando()">Transmitir Comando LoRa</button>
    </div>
  </div>

  <script>
    setInterval(() => {
      fetch('/api/datos').then(r => r.json()).then(d => {
        temp.innerText = d.tempAire.toFixed(1) + ' °C';
        huma.innerText = d.humAire.toFixed(0) + ' %';
        hums.innerText = d.humSuelo.toFixed(0) + ' %';
        hums.className = d.alertaActiva ? 'val alerta' : 'val';
        umbAct.innerText = 'Umbral configurado: ' + d.umbralSuelo + '%';
        luz.innerText = d.luzPorcentaje + '% / PWM ' + d.pwmLuminaria + '%';
        riego.innerText = d.bombaActiva ? 'ACTIVO (ON)' : 'EN ESPERA (OFF)';
        enlace.innerText = `Enlace LoRa OK | RSSI: ${d.rssi.toFixed(1)} dBm | SNR: ${d.snr.toFixed(1)} dB | Último paquete: hace ${d.haceSeg}s`;
      });
    }, 1500);

    function enviarComando() {
      const url = `/api/comando?umbral=${umbral.value}&pwm=${pwm.value}&bomba=${bomba.value}`;
      fetch(url).then(r => r.text()).then(res => alert('Respuesta Gateway: ' + res));
    }
  </script>
</body>
</html>
)rawliteral";

void servirDatosJSON() {
    unsigned long segDesdeUltimo = (ultimaRecepcionMs == 0) ? 0 : (millis() - ultimaRecepcionMs) / 1000;
    String json = "{";
    json += "\"tempAire\":" + String(datosInvernadero.tempAire) + ",";
    json += "\"humAire\":" + String(datosInvernadero.humAire) + ",";
    json += "\"humSuelo\":" + String(datosInvernadero.humSuelo) + ",";
    json += "\"luzPorcentaje\":" + String(datosInvernadero.luzPorcentaje) + ",";
    json += "\"pwmLuminaria\":" + String(datosInvernadero.pwmLuminaria) + ",";
    json += "\"umbralSuelo\":" + String(datosInvernadero.umbralSuelo) + ",";
    json += "\"bombaActiva\":" + String(datosInvernadero.bombaActiva ? "true" : "false") + ",";
    json += "\"alertaActiva\":" + String(datosInvernadero.alertaActiva ? "true" : "false") + ",";
    json += "\"rssi\":" + String(ultimoRSSI) + ",";
    json += "\"snr\":" + String(ultimoSNR) + ",";
    json += "\"haceSeg\":" + String(segDesdeUltimo);
    json += "}";
    server.send(200, "application/json", json);
}

void procesarComandoWeb() {
    PaqueteComando cmd;
    cmd.nuevoUmbralSuelo  = server.hasArg("umbral") ? (uint8_t)server.arg("umbral").toInt() : 255;
    cmd.brilloManualPWM   = server.hasArg("pwm") ? (int8_t)server.arg("pwm").toInt() : -1;
    cmd.estadoBombaManual = server.hasArg("bomba") ? (int8_t)server.arg("bomba").toInt() : -1;

    Serial.println("[WEB -> LORA] Transmitiendo comando hacia Nodo 2...");
    bool enviado = loraGateway.enviarComando(cmd);
    server.send(200, "text/plain", enviado ? "Comando transmitido por LoRa" : "Error de transmisión LoRa");
}

void setup() {
    Serial.begin(115200);
    delay(300);

    // 1. Iniciar radio LoRa SX1262
    loraOk = loraGateway.iniciar();

    // 2. Iniciar pantalla OLED integrada (pines 21 y 22)
    oled.iniciar("NODO 3: GATEWAY WEB");

    // 3. Levantar Punto de Acceso Wi-Fi autónomo (sin depender de internet ni router)
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);
    ipActual = WiFi.softAPIP().toString(); // Siempre será 192.168.4.1

    Serial.printf("[NODO 3] LoRa: %s | Red Wi-Fi AP: %s | Web UI: http://%s\n",
                  loraOk ? "OK" : "ERROR", AP_SSID, ipActual.c_str());

    server.on("/", []() { server.send_P(200, "text/html", PAGINA_WEB); });
    server.on("/api/datos", servirDatosJSON);
    server.on("/api/comando", procesarComandoWeb);
    server.begin();
}

void loop() {
    server.handleClient();

    if (loraGateway.recibirTelemetria(datosInvernadero)) {
        ultimoRSSI = loraGateway.getUltimoRSSI();
        ultimoSNR  = loraGateway.getUltimoSNR();
        ultimaRecepcionMs = millis();

        Serial.printf("[LORA RX] T:%.1fC | Suelo:%.0f%% | Luz:%d%% | RSSI:%.1f dBm\n",
                      datosInvernadero.tempAire, datosInvernadero.humSuelo,
                      datosInvernadero.luzPorcentaje, ultimoRSSI);
    }

    unsigned long haceSeg = (ultimaRecepcionMs == 0) ? 0 : (millis() - ultimaRecepcionMs) / 1000;
    bool enlaceActivo = (ultimaRecepcionMs > 0) && (haceSeg <= 6);
    // El segundo parámetro en false muestra "AP: 192.168.4.1" en la OLED
    oled.mostrarEstadoGateway(loraOk, loraGateway.getCodigoEstado(), false, ipActual, enlaceActivo, ultimoRSSI, haceSeg);
}