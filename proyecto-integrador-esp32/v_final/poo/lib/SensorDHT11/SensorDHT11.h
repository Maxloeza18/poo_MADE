#ifndef SENSOR_DHT11_H
#define SENSOR_DHT11_H

#include <Arduino.h>
#include <DHT.h>
#include "NodoIoT.h"

class SensorDHT11 : public NodoIoT {
private:
    uint8_t _pin;
    DHT _dht;
    float _temperatura;
    float _humedad;
    float _umbralTemperatura;

public:
    SensorDHT11(String id, int pinDigital, unsigned long intervaloMs = 2000);

    void iniciar() override;
    void actualizar() override;

    float getTemperatura() const;
    float getHumedadAire() const;
    void setUmbralTemperatura(float grados);
    float getUmbralTemperatura() const;
    bool hayAlertaTemperatura() const;
};

#endif // SENSOR_DHT11_H