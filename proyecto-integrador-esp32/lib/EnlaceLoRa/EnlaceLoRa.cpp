#include "EnlaceLoRa.h"

EnlaceLoRa::EnlaceLoRa(int pinCS, int pinDIO1, int pinRST, int pinBUSY, float freqMHz)
    : _modulo(new Module(pinCS, pinDIO1, pinRST, pinBUSY)),
      _radio(_modulo),
      _frecuenciaMHz(freqMHz),
      _inicializado(false),
      _ultimoEnvio(0),
      _intervaloTxMs(2000) {}

EnlaceLoRa::~EnlaceLoRa() {
    delete _modulo;
}

bool EnlaceLoRa::iniciar() {
    int estado = _radio.begin(_frecuenciaMHz);
    if (estado != RADIOLIB_ERR_NONE) {
        _inicializado = false;
        return false;
    }
    _radio.setOutputPower(22); // Potencia máxima del DX-LR30-900M22S (22 dBm)
    _radio.startReceive();
    _inicializado = true;
    return true;
}

bool EnlaceLoRa::listoParaTransmitir() {
    unsigned long ahora = millis();
    if (ahora - _ultimoEnvio >= _intervaloTxMs) {
        _ultimoEnvio = ahora;
        return true;
    }
    return false;
}

bool EnlaceLoRa::enviarTelemetria(const PaqueteTelemetria& datos) {
    if (!_inicializado) return false;
    int estado = _radio.transmit((uint8_t*)&datos, sizeof(PaqueteTelemetria));
    _radio.startReceive();
    return (estado == RADIOLIB_ERR_NONE);
}

bool EnlaceLoRa::enviarComando(const PaqueteComando& cmd) {
    if (!_inicializado) return false;
    int estado = _radio.transmit((uint8_t*)&cmd, sizeof(PaqueteComando));
    _radio.startReceive();
    return (estado == RADIOLIB_ERR_NONE);
}

bool EnlaceLoRa::recibirTelemetria(PaqueteTelemetria& destino) {
    if (!_inicializado) return false;
    size_t len = _radio.getPacketLength();
    if (len == sizeof(PaqueteTelemetria)) {
        int estado = _radio.readData((uint8_t*)&destino, sizeof(PaqueteTelemetria));
        _radio.startReceive();
        return (estado == RADIOLIB_ERR_NONE);
    }
    return false;
}

bool EnlaceLoRa::recibirComando(PaqueteComando& destino) {
    if (!_inicializado) return false;
    size_t len = _radio.getPacketLength();
    if (len == sizeof(PaqueteComando)) {
        int estado = _radio.readData((uint8_t*)&destino, sizeof(PaqueteComando));
        _radio.startReceive();
        return (estado == RADIOLIB_ERR_NONE);
    }
    return false;
}

void EnlaceLoRa::setIntervaloTx(unsigned long ms) {
    _intervaloTxMs = ms;
}

float EnlaceLoRa::getUltimoRSSI() {
    return _radio.getRSSI();
}