#include "MonitorOLED.h"

MonitorOLED::MonitorOLED(int pinSDA, int pinSCL)
    : _oled(128, 64, &Wire, -1),
      _pinSDA(pinSDA),
      _pinSCL(pinSCL),
      _ultimoRefresco(0) {}

bool MonitorOLED::iniciar(const String& tituloNodo) {
    Wire.begin(_pinSDA, _pinSCL);
    if (!_oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
        return false;
    }
    _oled.clearDisplay();
    _oled.setTextColor(SSD1306_WHITE);
    _oled.setTextSize(1);
    _oled.setCursor(0, 0);
    _oled.println(tituloNodo);
    _oled.drawLine(0, 10, 128, 10, SSD1306_WHITE);
    _oled.setCursor(0, 22);
    _oled.println("Iniciando radios...");
    _oled.display();
    return true;
}

void MonitorOLED::mostrarEstadoBridge(bool espNowOk, bool loraOk, int codLora, bool enlaceActivo,
                                      unsigned long paquetesTx, unsigned long haceSeg) {
    unsigned long ahora = millis();
    if (ahora - _ultimoRefresco < _intervaloMs) return;
    _ultimoRefresco = ahora;

    _oled.clearDisplay();
    _oled.setTextSize(1);
    _oled.setCursor(0, 0);
    _oled.println("NODO 2: PUENTE LORA");
    _oled.drawLine(0, 10, 128, 10, SSD1306_WHITE);

    _oled.setCursor(0, 15);
    _oled.print("ESP-NOW: ");
    _oled.println(espNowOk ? "OK" : "ERROR");

    _oled.setCursor(0, 27);
    _oled.print("LoRa915: ");
    if (loraOk) {
        _oled.println("OK (22dBm)");
    } else {
        _oled.print("ERR ");
        _oled.println(codLora);
    }

    _oled.setCursor(0, 39);
    _oled.print("Estado:  ");
    _oled.println(enlaceActivo ? "CONECTADO" : "ESPERANDO...");

    _oled.setCursor(0, 52);
    _oled.print("TX:");
    _oled.print(paquetesTx);
    _oled.print(" | Hace:");
    _oled.print(haceSeg);
    _oled.print("s");

    _oled.display();
}

void MonitorOLED::mostrarEstadoGateway(bool loraOk, int codLora, bool wifiOk, const String& ipTexto,
                                       bool enlaceActivo, float rssi, unsigned long haceSeg) {
    unsigned long ahora = millis();
    if (ahora - _ultimoRefresco < _intervaloMs) return;
    _ultimoRefresco = ahora;

    _oled.clearDisplay();
    _oled.setTextSize(1);
    _oled.setCursor(0, 0);
    _oled.println("NODO 3: GATEWAY WEB");
    _oled.drawLine(0, 10, 128, 10, SSD1306_WHITE);

    _oled.setCursor(0, 14);
    _oled.print("LoRa915: ");
    if (loraOk) {
        _oled.println("OK");
    } else {
        _oled.print("ERR ");
        _oled.println(codLora);
    }

    _oled.setCursor(0, 25);
    _oled.print(wifiOk ? "IP: " : "AP: ");
    _oled.println(ipTexto);

    _oled.setCursor(0, 38);
    _oled.print("Enlace: ");
    _oled.println(enlaceActivo ? "FUNCIONANDO" : "SIN SENAL");

    _oled.setCursor(0, 52);
    _oled.print("RSSI:");
    _oled.print((int)rssi);
    _oled.print("dBm | ");
    _oled.print(haceSeg);
    _oled.print("s");

    _oled.display();
}