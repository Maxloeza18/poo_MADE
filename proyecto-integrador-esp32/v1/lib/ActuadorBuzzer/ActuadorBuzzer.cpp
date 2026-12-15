#include "ActuadorBuzzer.h"

ActuadorBuzzer::ActuadorBuzzer(String id, int pinBuzzer, uint8_t canalPWM, unsigned long intervaloMs)
    : NodoIoT(id, pinBuzzer, intervaloMs),
      _canalPWM(canalPWM),
      _alarmaActiva(false),
      _estadoTono(false),
      _frecuenciaHz(2400) {}

void ActuadorBuzzer::iniciar() {
    ledcSetup(_canalPWM, _frecuenciaHz, 8);
    ledcAttachPin(_pin, _canalPWM);
    ledcWriteTone(_canalPWM, 0);
    _conectado = true;
}

void ActuadorBuzzer::actualizar() {
    if (!_alarmaActiva) {
        if (_estadoTono) {
            ledcWriteTone(_canalPWM, 0);
            _estadoTono = false;
        }
        return;
    }

    unsigned long ahora = millis();
    if (ahora - _ultimoTiempoEjecucion >= _intervaloMs) {
        _ultimoTiempoEjecucion = ahora;
        _estadoTono = !_estadoTono;
        ledcWriteTone(_canalPWM, _estadoTono ? _frecuenciaHz : 0);
    }
}

void ActuadorBuzzer::setAlarma(bool activar) {
    _alarmaActiva = activar;
}

bool ActuadorBuzzer::isAlarmaActiva() const {
    return _alarmaActiva;
}

void ActuadorBuzzer::setFrecuencia(unsigned int hz) {
    _frecuenciaHz = constrain(hz, 500, 5000);
}