// Iconos dibujados con primitivas (se sustituiran por bitmaps en la fase 2).
#pragma once
#include <Arduino.h>

namespace icons {

// Barras de cobertura WiFi. (x, y) = esquina superior izquierda, s = escala.
// Ocupa (4*3*s + 3*s) x (4*3*s) px. Sin conexion: barras vacias con un aspa.
void wifi(int16_t x, int16_t y, int rssi, bool connected, uint8_t s = 1);
int16_t wifiWidth(uint8_t s = 1);

// Bateria 22x11 px. pct < 0 = desconocido (no se dibuja).
void battery(int16_t x, int16_t y, int pct);

// Circulo negro con una marca de verificacion blanca.
void check(int16_t cx, int16_t cy, int16_t r);

// Campana centrada en cx; y = parte superior; s = alto aproximado.
void bell(int16_t cx, int16_t y, int16_t s);

}  // namespace icons
