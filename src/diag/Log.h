// Registro de eventos en memoria para diagnosticar a distancia (sin cable USB):
// las ultimas lineas con el tiempo desde el arranque. Se ve en http://<ip>/log
//
// Tambien un perro guardian del loop(): cada parte del bucle anota su fase. Si el
// bucle no termina en LOOP_STUCK_MS, se guarda la fase en la memoria RTC (que
// sobrevive al reinicio) y se reinicia la placa. Al arrancar, hangReport() dice
// donde se quedo colgado (o en que fase estaba si salto el watchdog del chip).
#pragma once
#include <Arduino.h>

namespace diag {

enum Phase : uint8_t {
  P_SETUP, P_OTA, P_WIFI, P_MQTT, P_MQTT_CONNECT, P_HTTP, P_BUTTONS, P_LEDS,
  P_NFC, P_SCREEN, P_STATUS, P_IDLE, P_END, P_COUNT
};

// Anade una linea (formato printf). Tambien la escribe en el puerto serie.
void log(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
// Todas las lineas guardadas, de la mas antigua a la mas reciente
String dump();

void phase(Phase p);
void loopDone();
void startWatchdog();
// Texto sobre el arranque anterior si se colgo o salto un watchdog; vacio si no
String hangReport(bool chipWatchdog);

}  // namespace diag
