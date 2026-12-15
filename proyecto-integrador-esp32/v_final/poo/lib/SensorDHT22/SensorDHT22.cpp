#include "SensorDHT22.h"

SensorDHT22::SensorDHT22(String id, int pinDigital, unsigned long intervaloMs)
    : NodoIoT(id, pinDigital, intervaloMs),
      _dht(pinDigital, DHT22),
      _temperatura(NAN),
      _humedadAire(NAN),
      _umbralTemperatura(35.0f) {}

void SensorDHT22::iniciar() {
    _dht.begin();
    _conectado = true;
}

void SensorDHT22::actualizar() {
    unsigned long ahora = millis();
    if (ahora - _ultimoTiempoEjecucion < _intervaloMs) {
        return;
    }
    _ultimoTiempoEjecucion = ahora;

    float temperatura = _dht.readTemperature();
    float humedad = _dht.readHumidity();

    if (!isnan(temperatura) && !isnan(humedad)) {
        _temperatura = temperatura;
        _humedadAire = humedad;
        _conectado = true;
    } else {
        _conectado = false;
    }
}

float SensorDHT22::getTemperatura() const {
    return isnan(_temperatura) ? 0.0f : _temperatura;
}

float SensorDHT22::getHumedadAire() const {
    return isnan(_humedadAire) ? 0.0f : _humedadAire;
}

void SensorDHT22::setUmbralTemperatura(float grados) {
    _umbralTemperatura = grados;
}

float SensorDHT22::getUmbralTemperatura() const {
    return _umbralTemperatura;
}

bool SensorDHT22::hayAlertaTemperatura() const {
    return !isnan(_temperatura) && _temperatura >= _umbralTemperatura;
}
