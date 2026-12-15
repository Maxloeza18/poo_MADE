#ifndef ACTUADOR_BUZZER_H
#define ACTUADOR_BUZZER_H

#include "NodoIoT.h"

class ActuadorBuzzer : public NodoIoT {
private:
    uint8_t _canalPWM;
    bool _alarmaActiva;
    bool _pitidoActivo;

public:
    ActuadorBuzzer(String id, int pinSalida, uint8_t canalPWM = 1,
                   unsigned long intervaloPitidoMs = 400);

    void iniciar() override;
    void actualizar() override;
    void setAlarma(bool activa);
};

#endif
