#include "ActuadorBuzzer.h"

ActuadorBuzzer::ActuadorBuzzer(String id, int pinSalida, uint8_t canalPWM,
                               unsigned long intervaloPitidoMs)
    : NodoIoT(id, pinSalida, intervaloPitidoMs),
      _canalPWM(canalPWM),
      _alarmaActiva(false),
      _pitidoActivo(false) {}

void ActuadorBuzzer::iniciar() {
    ledcSetup(_canalPWM, 2000, 8);
    ledcAttachPin(_pin, _canalPWM);
    ledcWrite(_canalPWM, 0);
    _conectado = true;
}

void ActuadorBuzzer::actualizar() {
    unsigned long ahora = millis();

    if (!_alarmaActiva) {
        _pitidoActivo = false;
        ledcWrite(_canalPWM, 0);
        _ultimoTiempoEjecucion = ahora;
        return;
    }

    if (ahora - _ultimoTiempoEjecucion >= _intervaloMs) {
        _ultimoTiempoEjecucion = ahora;
        _pitidoActivo = !_pitidoActivo;
        ledcWrite(_canalPWM, _pitidoActivo ? 128 : 0);
    }
}

void ActuadorBuzzer::setAlarma(bool activa) {
    _alarmaActiva = activa;
}
