#include <Arduino.h>
#include <SPI.h>
#include "NodoIoT.h"
#include "SensorHumedad.h"
#include "SensorDHT11.h"
#include "SensorLuz.h"
#include "ActuadorRele.h"
#include "ActuadorPWM.h"
#include "ActuadorBuzzer.h"
#include "ControlEncoder.h"
#include "PantallaHMI.h"
#include "EnlaceLoRa.h"

// === GPIOs DEL PROTOTIPO FÍSICO ===
#define PIN_DHT11       17
#define PIN_SENSOR_HUM  /* Tu GPIO ADC1 Suelo */
#define PIN_SENSOR_LDR  /* Tu GPIO ADC1 LDR */

#define PIN_RELE_BOMBA  /* Tu GPIO Relé */
#define PIN_PWM_LUZ     /* Tu GPIO PWM Luminaria */
#define PIN_BUZZER      /* Tu GPIO Buzzer */

#define PIN_TFT_CS      /* Tu GPIO CS ST7735 */
#define PIN_TFT_DC      /* Tu GPIO DC ST7735 */
#define PIN_TFT_RST     -1

#define PIN_ENC_CLK     /* Tu GPIO CLK KY-040 */
#define PIN_ENC_DT      /* Tu GPIO DT KY-040 */
#define PIN_ENC_SW      /* Tu GPIO SW KY-040 */

#define PIN_LORA_CS     /* Tu GPIO NSS DX-LR30 */
#define PIN_LORA_DIO1   /* Tu GPIO DIO1 DX-LR30 */
#define PIN_LORA_RST    /* Tu GPIO NRST DX-LR30 */
#define PIN_LORA_BUSY   /* Tu GPIO BUSY DX-LR30 */
// ==================================

SensorHumedad  sensorSuelo("HUM_SUELO", PIN_SENSOR_HUM, 500);
SensorDHT11    sensorAmbiente("DHT11_AMB", PIN_DHT11, 2000);
SensorLuz      sensorLuz("LDR_LUZ", PIN_SENSOR_LDR, 400);
ActuadorRele   bombaRiego("RELE_RIEGO", PIN_RELE_BOMBA);
ActuadorPWM    luminariaPWM("PWM_LUZ", PIN_PWM_LUZ, 0);
ActuadorBuzzer buzzerAlerta("BUZZER_1", PIN_BUZZER, 1, 400);

const int TOTAL_NODOS = 6;
NodoIoT* redNodos[TOTAL_NODOS] = {
    &sensorSuelo,
    &sensorAmbiente,
    &sensorLuz,
    &bombaRiego,
    &luminariaPWM,
    &buzzerAlerta
};

ControlEncoder encoder(PIN_ENC_CLK, PIN_ENC_DT, PIN_ENC_SW);
PantallaHMI    hmi(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);
EnlaceLoRa     loraNodo(PIN_LORA_CS, PIN_LORA_DIO1, PIN_LORA_RST, PIN_LORA_BUSY, 915.0);

void setup() {
    Serial.begin(115200);

    for (int i = 0; i < TOTAL_NODOS; i++) {
        redNodos[i]->iniciar();
    }

    encoder.iniciar();
    hmi.iniciar(INITR_BLACKTAB);

    if (!loraNodo.iniciar()) {
        Serial.println("Error iniciando DX-LR30-900M22S (SX1262)");
    }
}

void loop() {
    // 1. Interfaz física local
    encoder.actualizar();
    hmi.procesarEntrada(&encoder, &sensorSuelo, &bombaRiego, &luminariaPWM);

    // 2. Actualización polimórfica de los 6 nodos
    for (int i = 0; i < TOTAL_NODOS; i++) {
        redNodos[i]->actualizar();
    }

    // 3. Lazos de control automático y alarma sonora
    bool alertaGeneral = sensorSuelo.hayAlerta() || sensorAmbiente.hayAlertaTemperatura();
    buzzerAlerta.setAlarma(alertaGeneral);

    if (bombaRiego.isModoAutomatico()) {
        bombaRiego.setEstado(sensorSuelo.hayAlerta());
    }

    if (luminariaPWM.isModoAutomatico()) {
        int brillo = constrain(100 - sensorLuz.getPorcentajeLuz(), 0, 100);
        luminariaPWM.setPorcentajeBrillo(brillo);
    }

    // 4. Recepción de comandos remotos desde el Gateway Web por LoRa
    PaqueteComando cmdRecibido;
    if (loraNodo.recibirComando(cmdRecibido)) {
        if (cmdRecibido.nuevoUmbralSuelo <= 100) {
            sensorSuelo.setUmbralAlerta(cmdRecibido.nuevoUmbralSuelo);
        }
        if (cmdRecibido.brilloManualPWM >= 0) {
            luminariaPWM.setModoAutomatico(false);
            luminariaPWM.setPorcentajeBrillo(cmdRecibido.brilloManualPWM);
        } else {
            luminariaPWM.setModoAutomatico(true);
        }
        if (cmdRecibido.estadoBombaManual >= 0) {
            bombaRiego.setModoAutomatico(false);
            bombaRiego.setEstado(cmdRecibido.estadoBombaManual == 1);
        } else {
            bombaRiego.setModoAutomatico(true);
        }
    }

    // 5. Envío periódico de telemetría por LoRa al Gateway Web
    if (loraNodo.listoParaTransmitir()) {
        PaqueteTelemetria tx;
        tx.tempAire      = sensorAmbiente.getTemperatura();
        tx.humAire       = sensorAmbiente.getHumedadAire();
        tx.humSuelo      = sensorSuelo.getHumedad();
        tx.luzPorcentaje = sensorLuz.getPorcentajeLuz();
        tx.pwmLuminaria  = luminariaPWM.getPorcentajeBrillo();
        tx.umbralSuelo   = sensorSuelo.getUmbralAlerta();
        tx.bombaActiva   = bombaRiego.getEstado();
        tx.alertaActiva  = alertaGeneral;
        loraNodo.enviarTelemetria(tx);
    }

    // 6. Refresco de pantalla TFT ST7735
    hmi.renderizar(&sensorSuelo, &sensorAmbiente, &sensorLuz, &bombaRiego, &luminariaPWM);
}