#ifndef ENLACE_LORA_H
#define ENLACE_LORA_H

#include <Arduino.h>
#include <RadioLib.h>

// Estructura empaquetada para transmisión binaria eficiente por LoRa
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
    uint8_t nuevoUmbralSuelo; // 255 = sin cambio
    int8_t brilloManualPWM;   // -1 = automático, 0..100 = manual
    int8_t estadoBombaManual; // -1 = automático, 0 = OFF, 1 = ON
};

class EnlaceLoRa {
private:
    SX1262 _radio;
    Module* _modulo;
    float _frecuenciaMHz;
    bool _inicializado;
    unsigned long _ultimoEnvio;
    unsigned long _intervaloTxMs;

public:
    // Pines estándar de control del DX-LR30-900M22S (NSS/CS, DIO1, NRST, BUSY)
    EnlaceLoRa(int pinCS, int pinDIO1, int pinRST, int pinBUSY, float freqMHz = 915.0);
    ~EnlaceLoRa();

    bool iniciar();
    bool enviarTelemetria(const PaqueteTelemetria& datos);
    bool enviarComando(const PaqueteComando& cmd);
    bool recibirTelemetria(PaqueteTelemetria& destino);
    bool recibirComando(PaqueteComando& destino);

    void setIntervaloTx(unsigned long ms);
    bool listoParaTransmitir();
    float getUltimoRSSI();
};

#endif