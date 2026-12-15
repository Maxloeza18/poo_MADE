#ifndef ENLACE_LORA_H
#define ENLACE_LORA_H

#include <Arduino.h>
#include <SPI.h>
#include <RadioLib.h>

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
    uint8_t nuevoUmbralSuelo;
    int8_t brilloManualPWM;
    int8_t estadoBombaManual;
};

#endif // PAQUETES_INVERNADERO_H

class EnlaceLoRa {
private:
    // Pines fijos verificados en tus placas gemelas
    static constexpr int PIN_NSS  = 5;
    static constexpr int PIN_DIO1 = 33;
    static constexpr int PIN_NRST = 14;
    static constexpr int PIN_BUSY = 32;
    static constexpr int PIN_RXEN = 26;
    static constexpr int PIN_TXEN = 27;

    Module _modulo;
    SX1262 _radio;
    float _frecuenciaMHz;
    bool _inicializado;
    int _ultimoCodigoEstado;

    static volatile bool _paqueteRecibido;
    static void IRAM_ATTR onPaqueteRecibido();

public:
    EnlaceLoRa(float freqMHz = 915.0);

    bool iniciar();
    bool enviarTelemetria(const PaqueteTelemetria& datos);
    bool enviarComando(const PaqueteComando& cmd);
    bool recibirTelemetria(PaqueteTelemetria& destino);
    bool recibirComando(PaqueteComando& destino);

    int getCodigoEstado() const;
    float getUltimoRSSI();
    float getUltimoSNR();
};

#endif