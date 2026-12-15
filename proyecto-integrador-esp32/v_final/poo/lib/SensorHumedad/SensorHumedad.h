#ifndef SENSOR_HUMEDAD_H
#define SENSOR_HUMEDAD_H

#include "NodoIoT.h"

class SensorHumedad : public NodoIoT {
private:
    int _lecturaCruda;
    float _porcentajeHumedad;
    int _umbralAlerta;
    int _valorSeco;
    int _valorMojado;

public:
    SensorHumedad(String id, int pinADC, unsigned long intervaloMs = 500);

    void iniciar() override;
    void actualizar() override;

    void setUmbralAlerta(int porcentaje);
    int getUmbralAlerta() const;
    float getHumedad() const;
    int getLecturaCruda() const;
    bool hayAlerta() const;
};

#endif