#ifndef ENLACE_ESPNOW_H
#define ENLACE_ESPNOW_H

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>

#ifndef PAQUETES_INVERNADERO_H
#define PAQUETES_INVERNADERO_H

struct __attribute__((packed)) PaqueteTelemetria {
    float tempAire;
    float humAire;
    float humSuelo;
    uint8_t luzPorcentaje;
    uint8_t pwmLuminaria;
    uint8_t umbralSuelo;
    bool bombaActiva;
    bool alertaActiva;
};

struct __attribute__((packed)) PaqueteComando {
    uint8_t nuevoUmbralSuelo; // 255 = mantener actual
    int8_t brilloManualPWM;   // -1 = automático, 0..100 = manual
    int8_t estadoBombaManual; // -1 = automático, 0 = OFF, 1 = ON
};

#endif // PAQUETES_INVERNADERO_H

class EnlaceEspNow {
private:
    uint8_t _macDestino[6];
    uint8_t _canalWifi;
    bool _inicializado;

    static PaqueteTelemetria _bufferTelemetria;
    static PaqueteComando _bufferComando;
    static volatile bool _nuevaTelemetria;
    static volatile bool _nuevoComando;

    static void onDataRecv(const esp_now_recv_info_t* info, const uint8_t* data, int len);

public:
    EnlaceEspNow(const uint8_t macPeer[6], uint8_t canalWifi = 1);

    bool iniciar();
    bool enviarTelemetria(const PaqueteTelemetria& datos);
    bool enviarComando(const PaqueteComando& cmd);

    bool leerTelemetria(PaqueteTelemetria& destino);
    bool leerComando(PaqueteComando& destino);
};

#endif