#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "EnlaceLoRa.h"

// Credenciales Wi-Fi local (o modo AP)
const char* WIFI_SSID = "TU_RED_WIFI";
const char* WIFI_PASS = "TU_PASSWORD";

// Pines del módulo LoRa DX-LR30-900M22S en el ESP32 Gateway
#define GW_LORA_CS   5
#define GW_LORA_DIO1 2
#define GW_LORA_RST  14
#define GW_LORA_BUSY 4

EnlaceLoRa loraGateway(GW_LORA_CS, GW_LORA_DIO1, GW_LORA_RST, GW_LORA_BUSY, 915.0);
WebServer server(80);

PaqueteTelemetria ultimaTelemetria = {0, 0, 0, 0, 0, 30, false, false};
float ultimoRSSI = 0.0;

const char HTML_INTERFAZ[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Invernadero IoT - Gateway LoRa</title>
  <style>
    body { font-family: system-ui, sans-serif; background: #0f172a; color: #f8fafc; margin: 0; padding: 20px; }
    h1 { color: #38bdf8; text-align: center; }
    .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(220px, 1fr)); gap: 16px; max-width: 900px; margin: auto; }
    .card { background: #1e293b; border-radius: 12px; padding: 18px; border: 1px solid #334155; }
    .val { font-size: 2rem; font-weight: bold; color: #4ade80; margin: 8px 0; }
    .alerta { color: #f87171 !important; }
    input[type=range] { width: 100%; }
    button { background: #0284c7; color: white; border: none; padding: 10px 14px; border-radius: 8px; cursor: pointer; margin-top: 8px; width: 100%; }
  </style>
</head>
<body>
  <h1>SCADA Invernadero - Enlace LoRa 915 MHz</h1>
  <div class="grid">
    <div class="card"><h3>Temperatura Aire</h3><div id="temp" class="val">-- °C</div></div>
    <div class="card"><h3>Humedad Relativa</h3><div id="huma" class="val">-- %</div></div>
    <div class="card"><h3>Humedad Suelo</h3><div id="hums" class="val">-- %</div></div>
    <div class="card"><h3>Luz LDR / PWM</h3><div id="luz" class="val">-- %</div></div>
    <div class="card"><h3>Estado Riego / Señal</h3><div id="riego" class="val">--</div><small id="rssi">RSSI: -- dBm</small></div>
    <div class="card">
      <h3>Control Remoto LoRa</h3>
      <label>Umbral Suelo: <span id="uVal">30</span>%</label>
      <input type="range" id="umbral" min="0" max="100" value="30" oninput="uVal.innerText=this.value">
      <label>Brillo PWM (-1 = Auto): <span id="pVal">-1</span></label>
      <input type="range" id="pwm" min="-1" max="100" value="-1" oninput="pVal.innerText=this.value">
      <button onclick="enviarCmd()">Enviar Comando LoRa</button>
    </div>
  </div>
  <script>
    setInterval(() => {
      fetch('/api/telemetria').then(r => r.json()).then(d => {
        temp.innerText = d.tempAire.toFixed(1) + ' °C';
        huma.innerText = d.humAire.toFixed(0) + ' %';
        hums.innerText = d.humSuelo.toFixed(0) + ' %';
        hums.className = d.alertaActiva ? 'val alerta' : 'val';
        luz.innerText = d.luzPorcentaje + '% / PWM ' + d.pwmLuminaria + '%';
        riego.innerText = d.bombaActiva ? 'BOMBA ON' : 'BOMBA OFF';
        rssi.innerText = 'RSSI LoRa: ' + d.rssi + ' dBm';
      });
    }, 1500);
    function enviarCmd() {
      fetch(`/api/comando?umbral=${umbral.value}&pwm=${pwm.value}`);
    }
  </script>
</body>
</html>
)rawliteral";

void handleTelemetriaJSON() {
    String json = "{";
    json += "\"tempAire\":" + String(ultimaTelemetria.tempAire) + ",";
    json += "\"humAire\":" + String(ultimaTelemetria.humAire) + ",";
    json += "\"humSuelo\":" + String(ultimaTelemetria.humSuelo) + ",";
    json += "\"luzPorcentaje\":" + String(ultimaTelemetria.luzPorcentaje) + ",";
    json += "\"pwmLuminaria\":" + String(ultimaTelemetria.pwmLuminaria) + ",";
    json += "\"bombaActiva\":" + String(ultimaTelemetria.bombaActiva ? "true" : "false") + ",";
    json += "\"alertaActiva\":" + String(ultimaTelemetria.alertaActiva ? "true" : "false") + ",";
    json += "\"rssi\":" + String(ultimoRSSI);
    json += "}";
    server.send(200, "application/json", json);
}

void handleComandoLoRa() {
    PaqueteComando cmd;
    cmd.nuevoUmbralSuelo  = server.hasArg("umbral") ? server.arg("umbral").toInt() : 255;
    cmd.brilloManualPWM   = server.hasArg("pwm") ? server.arg("pwm").toInt() : -1;
    cmd.estadoBombaManual = server.hasArg("bomba") ? server.arg("bomba").toInt() : -1;
    bool ok = loraGateway.enviarComando(cmd);
    server.send(200, "text/plain", ok ? "CMD_ENVIADO" : "ERROR_TX");
}

void setup() {
    Serial.begin(115200);
    loraGateway.iniciar();

    WiFi.begin(WIFI_SSID, WIFI_PASS);
    while (WiFi.status() != WL_CONNECTED) {
        delay(250);
    }
    Serial.print("Gateway Web IP: ");
    Serial.println(WiFi.localIP());

    server.on("/", []() { server.send_P(200, "text/html", HTML_INTERFAZ); });
    server.on("/api/telemetria", handleTelemetriaJSON);
    server.on("/api/comando", handleComandoLoRa);
    server.begin();
}

void loop() {
    server.handleClient();
    if (loraGateway.recibirTelemetria(ultimaTelemetria)) {
        ultimoRSSI = loraGateway.getUltimoRSSI();
    }
}