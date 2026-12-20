// Energia: modo de ahorro del WiFi y lectura de bateria.
// De momento solo esqueleto; se completa en la fase 6 (bateria, light sleep).
#pragma once
#include <Arduino.h>
#include <ESP8266WiFi.h>

#include "config.h"

namespace power {

inline void begin() {
  WiFi.setSleepMode(cfg::LIGHT_SLEEP ? WIFI_LIGHT_SLEEP : WIFI_NONE_SLEEP);
}

// Porcentaje de bateria, o -1 si no hay bateria medida.
inline int batteryPercent() {
  if (!cfg::HAS_BATTERY) return -1;
  // Pendiente: divisor de tension en A0 y curva de la LiPo.
  return -1;
}

}  // namespace power
