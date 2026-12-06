#ifndef ACTUADOR_BUZZER_H
#define ACTUADOR_BUZZER_H

#include "NodoIoT.h"

class ActuadorBuzzer : public NodoIoT {
private:
    uint8_t _canalPWM;
    bool _alarmaActiva;
    bool _estadoTono;
    unsigned int _frecuenciaHz;

public:
    ActuadorBuzzer(String id, int pinBuzzer, uint8_t canalPWM = 1, unsigned long intervaloMs = 400);

    void iniciar() override;
    void actualizar() override;

    void setAlarma(bool activar);
    bool isAlarmaActiva() const;
    void setFrecuencia(unsigned int hz);
};

#endif