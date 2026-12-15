#ifndef MONITOR_OLED_H
#define MONITOR_OLED_H

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

class MonitorOLED {
private:
    Adafruit_SSD1306 _oled;
    int _pinSDA;
    int _pinSCL;
    unsigned long _ultimoRefresco;
    const unsigned long _intervaloMs = 500;

public:
    MonitorOLED(int pinSDA = 21, int pinSCL = 22);

    bool iniciar(const String& tituloNodo);
    void mostrarEstadoBridge(bool espNowOk, bool loraOk, int codLora, bool enlaceActivo,
                             unsigned long paquetesTx, unsigned long haceSeg);
    void mostrarEstadoGateway(bool loraOk, int codLora, bool wifiOk, const String& ipTexto,
                              bool enlaceActivo, float rssi, unsigned long haceSeg);
};

#endif