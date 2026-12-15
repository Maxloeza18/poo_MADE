#ifndef SENSOR_DHT22_H
#define SENSOR_DHT22_H

#include "NodoIoT.h"
#include <DHT.h>

class SensorDHT22 : public NodoIoT {
private:
    DHT _dht;
    float _temperatura;
    float _humedadAire;
    float _umbralTemperatura;

public:
    SensorDHT22(String id, int pinDigital, unsigned long intervaloMs = 2000);

    void iniciar() override;
    void actualizar() override;

    float getTemperatura() const;
    float getHumedadAire() const;
    void setUmbralTemperatura(float grados);
    float getUmbralTemperatura() const;
    bool hayAlertaTemperatura() const;
};

#endif
