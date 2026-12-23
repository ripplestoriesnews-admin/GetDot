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

// ---- Bateria ----
struct Battery {
  float volts = 0;     // suavizado
  uint16_t raw = 0;    // ultima lectura media del ADC (para calibrar)
  bool valid = false;
  bool charging = false;
  uint32_t at = 0;
  float hist[4] = {0, 0, 0, 0};  // ultimas tensiones sin suavizar (~1 min)
  uint8_t n = 0;
};
inline Battery& batt() {
  static Battery b;
  return b;
}

// Mide si toca (o siempre con force). Media de 16 lecturas: el WiFi al transmitir
// hace caer la tension y mete ruido. Devuelve true si ha medido.
inline bool sampleBattery(bool force = false) {
  if (!cfg::HAS_BATTERY) return false;
  Battery& b = batt();
  if (!force && b.valid && millis() - b.at < cfg::BATT_SAMPLE_MS) return false;
  b.at = millis();
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogRead(A0);
    delayMicroseconds(200);
  }
  b.raw = sum / 16;
  float v = b.raw * cfg::BATT_SCALE / 1023.0f;
  // Carga sin cable de aviso: al enchufar la tension de la celda salta hacia
  // arriba y al desenchufar cae de golpe. Se compara con hace ~1 min.
  if (b.n >= 4) {
    float d = v - b.hist[b.n % 4];
    if (d >= cfg::BATT_CHARGE_JUMP_V) b.charging = true;
    if (d <= -cfg::BATT_CHARGE_JUMP_V) b.charging = false;
  }
  b.hist[b.n % 4] = v;
  if (b.n < 255) b.n++; else b.n = 4;
  // Saltos grandes (enchufar/desenchufar) se aplican sin esperar al suavizado
  bool jump = fabsf(v - b.volts) > 2 * cfg::BATT_CHARGE_JUMP_V;
  b.volts = (b.valid && !jump) ? b.volts * 0.7f + v * 0.3f : v;
  b.valid = true;
  return true;
}

inline float batteryVolts() { return batt().valid ? batt().volts : 0; }
inline int batteryMv() { return batt().valid ? (int)lroundf(batt().volts * 1000) : -1; }
inline int batteryRaw() { return batt().valid ? batt().raw : -1; }
inline bool batteryCharging() { return batt().valid && batt().charging; }

// Porcentaje segun la curva de descarga de una 18650 (no es lineal), o -1 si no
// hay bateria medida. Mientras carga sale algo optimista.
inline int batteryPercent() {
  if (!cfg::HAS_BATTERY || !batt().valid) return -1;
  static const float V[] = {cfg::BATT_EMPTY_V, 3.50f, 3.60f, 3.70f, 3.75f, 3.80f,
                            3.87f, 3.95f, 4.03f, 4.10f, 4.18f};  // 0,10..100 %
  float v = batt().volts;
  if (v <= V[0]) return 0;
  for (int i = 1; i < 11; i++) {
    if (v < V[i]) return (int)lroundf(10 * (i - 1 + (v - V[i - 1]) / (V[i] - V[i - 1])));
  }
  return 100;
}

// Rayas del icono (0..4)
inline int batteryLevel(int pct) {
  if (pct < 0) return -1;
  if (pct >= 80) return 4;
  if (pct >= 55) return 3;
  if (pct >= 30) return 2;
  if (pct >= 10) return 1;
  return 0;
}

}  // namespace power
