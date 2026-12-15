#include "EnlaceLoRa.h"

volatile bool EnlaceLoRa::_paqueteRecibido = false;

void IRAM_ATTR EnlaceLoRa::onPaqueteRecibido() {
    _paqueteRecibido = true;
}

EnlaceLoRa::EnlaceLoRa(float freqMHz)
    : _modulo(PIN_NSS, PIN_DIO1, PIN_NRST, PIN_BUSY),
      _radio(&_modulo),
      _frecuenciaMHz(freqMHz),
      _inicializado(false),
      _ultimoCodigoEstado(-999) {}

bool EnlaceLoRa::iniciar() {
    // Misma secuencia exacta que funcionó en test.cpp (sin SPI.begin manual previo)
    _radio.setRfSwitchPins(PIN_RXEN, PIN_TXEN);

    _ultimoCodigoEstado = _radio.begin(_frecuenciaMHz);

    // Si el SX1262 responde -707 (fallo de calibración TCXO), reintenta usando cristal pasivo (0.0V)
    if (_ultimoCodigoEstado == RADIOLIB_ERR_SPI_CMD_FAILED) {
        delay(50);
        _ultimoCodigoEstado = _radio.begin(_frecuenciaMHz, 125.0, 9, 7, 0x12, 22, 8, 0.0);
    }

    if (_ultimoCodigoEstado != RADIOLIB_ERR_NONE) {
        Serial.print("[LORA] Fallo begin() codigo: ");
        Serial.println(_ultimoCodigoEstado);
        _inicializado = false;
        return false;
    }

    _radio.setOutputPower(22);
    _radio.setPacketReceivedAction(onPaqueteRecibido);
    _radio.startReceive();
    _paqueteRecibido = false;

    _inicializado = true;
    return true;
}

bool EnlaceLoRa::enviarTelemetria(const PaqueteTelemetria& datos) {
    if (!_inicializado) return false;
    int estado = _radio.transmit((uint8_t*)&datos, sizeof(PaqueteTelemetria));
    _radio.startReceive();
    _paqueteRecibido = false;
    return (estado == RADIOLIB_ERR_NONE);
}

bool EnlaceLoRa::enviarComando(const PaqueteComando& cmd) {
    if (!_inicializado) return false;
    int estado = _radio.transmit((uint8_t*)&cmd, sizeof(PaqueteComando));
    _radio.startReceive();
    _paqueteRecibido = false;
    return (estado == RADIOLIB_ERR_NONE);
}

bool EnlaceLoRa::recibirTelemetria(PaqueteTelemetria& destino) {
    if (!_inicializado || !_paqueteRecibido) return false;
    _paqueteRecibido = false;

    size_t len = _radio.getPacketLength();
    if (len == sizeof(PaqueteTelemetria)) {
        int estado = _radio.readData((uint8_t*)&destino, sizeof(PaqueteTelemetria));
        _radio.startReceive();
        return (estado == RADIOLIB_ERR_NONE);
    }

    _radio.startReceive();
    return false;
}

bool EnlaceLoRa::recibirComando(PaqueteComando& destino) {
    if (!_inicializado || !_paqueteRecibido) return false;
    _paqueteRecibido = false;

    size_t len = _radio.getPacketLength();
    if (len == sizeof(PaqueteComando)) {
        int estado = _radio.readData((uint8_t*)&destino, sizeof(PaqueteComando));
        _radio.startReceive();
        return (estado == RADIOLIB_ERR_NONE);
    }

    _radio.startReceive();
    return false;
}

int EnlaceLoRa::getCodigoEstado() const {
    return _ultimoCodigoEstado;
}

float EnlaceLoRa::getUltimoRSSI() {
    return _radio.getRSSI();
}

float EnlaceLoRa::getUltimoSNR() {
    return _radio.getSNR();
}