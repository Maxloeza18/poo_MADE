#include "SensorDHT11.h"

SensorDHT11::SensorDHT11(String id, int pinDigital, unsigned long intervaloMs)
    : NodoIoT(id, pinDigital, intervaloMs),
      _dht(pinDigital, DHT11),
      _temperatura(NAN),
      _humedad(NAN),
      _umbralTemperatura(35.0f) {}

void SensorDHT11::iniciar() {
    _dht.begin();
    _conectado = true;
}

void SensorDHT11::actualizar() {
    unsigned long ahora = millis();
    if (ahora - _ultimoTiempoEjecucion < _intervaloMs) {
        return;
    }
    _ultimoTiempoEjecucion = ahora;

    float temperatura = _dht.readTemperature();
    float humedad = _dht.readHumidity();

    if (!isnan(temperatura) && !isnan(humedad)) {
        _temperatura = temperatura;
        _humedad = humedad;
        _conectado = true;
    } else {
        _conectado = false;
    }
}

float SensorDHT11::getTemperatura() const {
    return isnan(_temperatura) ? 0.0f : _temperatura;
}

float SensorDHT11::getHumedadAire() const {
    return isnan(_humedad) ? 0.0f : _humedad;
}

void SensorDHT11::setUmbralTemperatura(float grados) {
    _umbralTemperatura = grados;
}

float SensorDHT11::getUmbralTemperatura() const {
    return _umbralTemperatura;
}

bool SensorDHT11::hayAlertaTemperatura() const {
    return !isnan(_temperatura) && _temperatura >= _umbralTemperatura;
}