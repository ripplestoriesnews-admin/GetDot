// Energia: modo de ahorro del WiFi y lectura de bateria.
#pragma once
#include <Arduino.h>
#include <ESP8266WiFi.h>

#include "config.h"

namespace power {

inline bool& sleeping() {
  static bool s = false;
  return s;
}

inline void begin() {
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  sleeping() = false;
}

// Llamar en cada loop() con si el Dot esta en reposo. Cambia el modo del WiFi
// solo al entrar o salir del reposo, y en reposo hace una pausa corta: es
// durante delay() cuando el ESP8266 entra de verdad en light sleep.
inline void idleLoop(bool idle) {
  bool want = cfg::IDLE_LIGHT_SLEEP && idle;
  if (want != sleeping()) {
    sleeping() = want;
    WiFi.setSleepMode(want ? WIFI_LIGHT_SLEEP : WIFI_NONE_SLEEP);
    Serial.printf("[energia] light sleep %s\n", want ? "activado" : "desactivado");
  }
  if (want) delay(cfg::IDLE_LOOP_PAUSE_MS);
}

// Porcentaje de bateria, o -1 si no hay bateria medida.
inline int batteryPercent() {
  if (!cfg::HAS_BATTERY) return -1;
  // Pendiente: divisor de tension en A0 y curva de la LiPo.
  return -1;
}

}  // namespace power
