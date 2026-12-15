#include <Arduino.h>
#include <Network.h>
#include <WiFi.h>
#include "EnlaceEspNow.h"
#include "EnlaceLoRa.h"
#include "MonitorOLED.h"

// Coloca aquí la MAC real del ESP32 Nodo 1 (Sensores/HMI)
const uint8_t MAC_NODO_SENSORES[6] = {0x24, 0x6F, 0x28, 0x11, 0x22, 0x33};

// OLED integrada en SDA=21, SCL=22
#define OLED_SDA 21
#define OLED_SCL 22

EnlaceEspNow enlaceSensores(MAC_NODO_SENSORES, 1);
EnlaceLoRa   enlaceGateway; // Usa pines fijos: NSS=5, DIO1=33, NRST=14, BUSY=32, RXEN=26, TXEN=27, 915.0 MHz
MonitorOLED  oled(OLED_SDA, OLED_SCL);

bool espNowOk = false;
bool loraOk   = false;
unsigned long paquetesReenviados = 0;
unsigned long ultimaRecepcionMs  = 0;

void setup() {
    Serial.begin(115200);
    delay(300);

    oled.iniciar("NODO 2: PUENTE LORA");

    // 1. Iniciar LoRa primero antes de activar el radio Wi-Fi/ESP-NOW
    loraOk   = enlaceGateway.iniciar();
    // 2. Iniciar ESP-NOW hacia Nodo 1
    espNowOk = enlaceSensores.iniciar();

    Serial.printf("[NODO 2] LoRa: %s (cod: %d) | ESP-NOW: %s\n",
                  loraOk ? "OK" : "ERROR",
                  enlaceGateway.getCodigoEstado(),
                  espNowOk ? "OK" : "ERROR");
}

void loop() {
    // 1. Nodo 1 (ESP-NOW) -> Nodo 3 (LoRa)
    PaqueteTelemetria telemetria;
    if (enlaceSensores.leerTelemetria(telemetria)) {
        if (enlaceGateway.enviarTelemetria(telemetria)) {
            paquetesReenviados++;
            ultimaRecepcionMs = millis();
        }
    }

    // 2. Nodo 3 (LoRa) -> Nodo 1 (ESP-NOW)
    PaqueteComando comando;
    if (enlaceGateway.recibirComando(comando)) {
        enlaceSensores.enviarComando(comando);
    }

    // 3. Actualizar OLED integrada
    unsigned long haceSeg = (ultimaRecepcionMs == 0) ? 0 : (millis() - ultimaRecepcionMs) / 1000;
    bool enlaceActivo = (ultimaRecepcionMs > 0) && (haceSeg <= 6);
    oled.mostrarEstadoBridge(espNowOk, loraOk, enlaceGateway.getCodigoEstado(),enlaceActivo, paquetesReenviados, haceSeg);
}