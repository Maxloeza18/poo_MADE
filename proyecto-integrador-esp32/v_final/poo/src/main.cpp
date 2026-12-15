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
#include "EnlaceEspNow.h"
    
// === GPIOs DE TU PROTOTIPO FÍSICO (ESP32 DEVKIT V1) ===
#define PIN_DHT11       17   // Digital bidireccional con pull-up externa (4.7k - 10k)
#define PIN_SENSOR_HUM  34   // ADC1 (solo entrada, sin pull-up interna)
#define PIN_SENSOR_LDR  35   // ADC1 (solo entrada; usar divisor resistivo con LDR)

#define PIN_RELE_BOMBA  26   // Salida digital segura para módulo relé
#define PIN_PWM_LUZ     25   // Salida digital/PWM segura para MOSFET/driver LED
#define PIN_BUZZER      14   // Buzzer pasivo con PWM
#define PIN_LED_RGB_R   16   // RGB: una resistencia en serie por cada color
#define PIN_LED_RGB_G   21
#define PIN_LED_RGB_B   22

#define PIN_TFT_CS      5    // Chip Select SPI (VSPI MOSI=23, SCK=18)
#define PIN_TFT_DC      4    // Data/Command TFT ST7735
#define PIN_TFT_RST     -1   // Conectado a EN / 3.3V o reset por software

#define PIN_ENC_CLK     32   // GPIO con pull-up interna disponible
#define PIN_ENC_DT      33   // GPIO con pull-up interna disponible
#define PIN_ENC_SW      27   // Pulsador del KY-040 con pull-up interna
// ========================================================

// Reemplaza con la MAC real del ESP32 Nodo 2 (Puente LoRa)
const uint8_t MAC_NODO_PUENTE[6] = {0x94, 0x3C, 0xC6, 0x9E, 0x72, 0x78};

// Cambia a 1 si el LED RGB es de anodo comun.
#define RGB_ANODO_COMUN 0

// Instancias de Sensores y Actuadores (Subclases de NodoIoT)
SensorHumedad  sensorSuelo("HUM_SUELO", PIN_SENSOR_HUM, 500);
SensorDHT11    sensorAmbiente("DHT11_AMB", PIN_DHT11, 2000);
SensorLuz      sensorLuz("LDR_LUZ", PIN_SENSOR_LDR, 400);
ActuadorRele   bombaRiego("RELE_RIEGO", PIN_RELE_BOMBA);
ActuadorPWM    luminariaPWM("PWM_LUZ", PIN_PWM_LUZ, 0);
ActuadorBuzzer buzzerAlerta("BUZZER_1", PIN_BUZZER, 1, 80);

// Arreglo Polimórfico Global
const int TOTAL_NODOS = 6;
NodoIoT* redNodos[TOTAL_NODOS] = {
    &sensorSuelo,
    &sensorAmbiente,
    &sensorLuz,
    &bombaRiego,
    &luminariaPWM,
    &buzzerAlerta
};

// Periféricos de Interfaz Local y Enlace ESP-NOW
ControlEncoder encoder(PIN_ENC_CLK, PIN_ENC_DT, PIN_ENC_SW);
PantallaHMI    hmi(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);
EnlaceEspNow   enlacePuente(MAC_NODO_PUENTE, 1);

static const unsigned long INTERVALO_ESPNOW_MS = 1500;
static unsigned long ultimoEnvioEspNow = 0;

static const uint8_t CANAL_LED_RGB_R = 2;
static const uint8_t CANAL_LED_RGB_G = 3;
static const uint8_t CANAL_LED_RGB_B = 4;
static const unsigned long INTERVALO_PARPADEO_LED_MS = 500;
static const unsigned long DURACION_LED_ROJO_INICIO_MS = 1200;

static unsigned long ultimoUsoEncoder = 0;
static const unsigned long DURACION_SONIDO_ENCODER_MS = 200;

static void escribirColorRGB(uint8_t rojo, uint8_t verde, uint8_t azul) {
#if RGB_ANODO_COMUN
    rojo = 255 - rojo;
    verde = 255 - verde;
    azul = 255 - azul;
#endif
    ledcWrite(CANAL_LED_RGB_R, rojo);
    ledcWrite(CANAL_LED_RGB_G, verde);
    ledcWrite(CANAL_LED_RGB_B, azul);
}

static void iniciarIndicadorRGB() {
    ledcSetup(CANAL_LED_RGB_R, 5000, 8);
    ledcSetup(CANAL_LED_RGB_G, 5000, 8);
    ledcSetup(CANAL_LED_RGB_B, 5000, 8);
    ledcAttachPin(PIN_LED_RGB_R, CANAL_LED_RGB_R);
    ledcAttachPin(PIN_LED_RGB_G, CANAL_LED_RGB_G);
    ledcAttachPin(PIN_LED_RGB_B, CANAL_LED_RGB_B);
    escribirColorRGB(255, 0, 0);
}

static void actualizarIndicadorRGB(bool enFuncionamiento) {
    bool encendido = (millis() / INTERVALO_PARPADEO_LED_MS) % 2 == 0;
    if (!encendido) {
        escribirColorRGB(0, 0, 0);
    } else if (enFuncionamiento) {
        escribirColorRGB(0, 255, 0);
    } else {
        escribirColorRGB(0, 0, 255);
    }
}

void setup() {
    Serial.begin(115200);

    iniciarIndicadorRGB();
    delay(DURACION_LED_ROJO_INICIO_MS);

    for (int i = 0; i < TOTAL_NODOS; i++) {
        redNodos[i]->iniciar();
    }

    encoder.iniciar();
    hmi.iniciar(INITR_BLACKTAB);

    if (!enlacePuente.iniciar()) {
        Serial.println("[ERROR] Fallo inicializando ESP-NOW en Nodo 1");
    } else {
        Serial.println("[OK] ESP-NOW listo hacia Nodo 2 (Puente LoRa)");
    }
}

void loop() {
    // 1. Lectura inmediata del KY-040 y sonido del buzzer al mover/pulsar
    encoder.actualizar();

    unsigned long ahoraEncoder = millis();
    int deltaEncoder = encoder.leerDelta();
    bool pulsacionEncoder = encoder.leerPulsacion();
    if (deltaEncoder != 0 || pulsacionEncoder) {
        ultimoUsoEncoder = ahoraEncoder;
    }

    bool buzzerPorEncoder =
        (ahoraEncoder - ultimoUsoEncoder) <= DURACION_SONIDO_ENCODER_MS;
    buzzerAlerta.setAlarma(buzzerPorEncoder);

    hmi.procesarEntrada(&encoder, &sensorSuelo, &bombaRiego, &luminariaPWM);

    // 2. Actualización polimórfica no bloqueante de los 6 nodos físicos
    for (int i = 0; i < TOTAL_NODOS; i++) {
        redNodos[i]->actualizar();
    }

    // 3. Lazo de control automático local de riego y luminaria
    if (bombaRiego.isModoAutomatico()) {
        bombaRiego.setEstado(sensorSuelo.hayAlerta());
    }

    if (luminariaPWM.isModoAutomatico()) {
        int brillo = constrain(100 - sensorLuz.getPorcentajeLuz(), 0, 100);
        luminariaPWM.setPorcentajeBrillo(brillo);
    }

    // 4. Recepción de comandos remotos reenviados desde Nodo 2 por ESP-NOW
    PaqueteComando cmd;
    if (enlacePuente.leerComando(cmd)) {
        if (cmd.nuevoUmbralSuelo <= 100) {
            sensorSuelo.setUmbralAlerta(cmd.nuevoUmbralSuelo);
        }
        if (cmd.brilloManualPWM >= 0) {
            luminariaPWM.setModoAutomatico(false);
            luminariaPWM.setPorcentajeBrillo(cmd.brilloManualPWM);
        } else {
            luminariaPWM.setModoAutomatico(true);
        }
        if (cmd.estadoBombaManual >= 0) {
            bombaRiego.setModoAutomatico(false);
            bombaRiego.setEstado(cmd.estadoBombaManual == 1);
        } else {
            bombaRiego.setModoAutomatico(true);
        }
    }

    // 5. Indicador RGB de estado del sistema y alerta general
    bool alertaGeneral =
        sensorSuelo.hayAlerta() || sensorAmbiente.hayAlertaTemperatura();

    bool enFuncionamiento =
        bombaRiego.getEstado() || luminariaPWM.getPorcentajeBrillo() > 0;
    actualizarIndicadorRGB(enFuncionamiento);

    // 6. Envío periódico de telemetría hacia Nodo 2 por ESP-NOW
    unsigned long ahora = millis();
    if (ahora - ultimoEnvioEspNow >= INTERVALO_ESPNOW_MS) {
        ultimoEnvioEspNow = ahora;

        PaqueteTelemetria tx;
        tx.tempAire      = sensorAmbiente.getTemperatura();
        tx.humAire       = sensorAmbiente.getHumedadAire();
        tx.humSuelo      = sensorSuelo.getHumedad();
        tx.luzPorcentaje = sensorLuz.getPorcentajeLuz();
        tx.pwmLuminaria  = luminariaPWM.getPorcentajeBrillo();
        tx.umbralSuelo   = sensorSuelo.getUmbralAlerta();
        tx.bombaActiva   = bombaRiego.getEstado();
        tx.alertaActiva  = alertaGeneral;

        enlacePuente.enviarTelemetria(tx);
    }

    // 7. Refresco de pantalla TFT ST7735
    hmi.renderizar(&sensorSuelo, &sensorAmbiente, &sensorLuz, &bombaRiego, &luminariaPWM);
}