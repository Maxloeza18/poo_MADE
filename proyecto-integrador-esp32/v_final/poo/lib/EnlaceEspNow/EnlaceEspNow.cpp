#include "EnlaceEspNow.h"

PaqueteTelemetria EnlaceEspNow::_bufferTelemetria = {0};
PaqueteComando EnlaceEspNow::_bufferComando = {255, -1, -1};
volatile bool EnlaceEspNow::_nuevaTelemetria = false;
volatile bool EnlaceEspNow::_nuevoComando = false;

EnlaceEspNow::EnlaceEspNow(const uint8_t macPeer[6], uint8_t canalWifi)
    : _canalWifi(canalWifi), _inicializado(false) {
    memcpy(_macDestino, macPeer, 6);
}

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
void EnlaceEspNow::onDataRecv(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
    (void)info;
#else
void EnlaceEspNow::onDataRecv(const uint8_t* mac, const uint8_t* data, int len) {
    (void)mac;
#endif
    if (data == nullptr || len <= 0) return;

    if (len == sizeof(PaqueteTelemetria)) {
        memcpy(&_bufferTelemetria, data, sizeof(PaqueteTelemetria));
        _nuevaTelemetria = true;
    } else if (len == sizeof(PaqueteComando)) {
        memcpy(&_bufferComando, data, sizeof(PaqueteComando));
        _nuevoComando = true;
    }
}

bool EnlaceEspNow::iniciar() {
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();

    if (esp_now_init() != ESP_OK) {
        return false;
    }

    esp_now_register_recv_cb(onDataRecv);

    esp_now_peer_info_t peerInfo = {};
    memcpy(peerInfo.peer_addr, _macDestino, 6);
    peerInfo.channel = _canalWifi;
    peerInfo.encrypt = false;

    if (esp_now_add_peer(&peerInfo) != ESP_OK) {
        return false;
    }

    _inicializado = true;
    return true;
}

bool EnlaceEspNow::enviarTelemetria(const PaqueteTelemetria& datos) {
    if (!_inicializado) return false;
    return (esp_now_send(_macDestino, (const uint8_t*)&datos, sizeof(PaqueteTelemetria)) == ESP_OK);
}

bool EnlaceEspNow::enviarComando(const PaqueteComando& cmd) {
    if (!_inicializado) return false;
    return (esp_now_send(_macDestino, (const uint8_t*)&cmd, sizeof(PaqueteComando)) == ESP_OK);
}

bool EnlaceEspNow::leerTelemetria(PaqueteTelemetria& destino) {
    if (_nuevaTelemetria) {
        _nuevaTelemetria = false;
        destino = _bufferTelemetria;
        return true;
    }
    return false;
}

bool EnlaceEspNow::leerComando(PaqueteComando& destino) {
    if (_nuevoComando) {
        _nuevoComando = false;
        destino = _bufferComando;
        return true;
    }
    return false;
}