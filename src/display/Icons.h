// Iconos dibujados con primitivas (se sustituiran por bitmaps en la fase 2).
#pragma once
#include <Arduino.h>

namespace icons {

// Icono de WiFi: punto y tres arcos que se rellenan segun la senal; los que
// no llegan se dibujan punteados. (x, y) = esquina superior izquierda,
// s = escala. Ocupa wifiWidth(s) x 12*s px. Sin conexion: todo punteado y un aspa.
void wifi(int16_t x, int16_t y, int rssi, bool connected, uint8_t s = 1);
int16_t wifiWidth(uint8_t s = 1);
// Nivel de senal 0..4 (4 = punto + 3 arcos) a partir del RSSI en dBm.
int wifiLevel(int rssi);

// Bateria 22x11 px. pct < 0 = desconocido (no se dibuja).
// Pila con 4 rayas (level 0..4); level < 0 no dibuja nada. Ocupa 24x12 px.
void battery(int16_t x, int16_t y, int level, bool charging = false);

// Circulo negro con una marca de verificacion blanca.
void check(int16_t cx, int16_t cy, int16_t r);

// Campana centrada en cx; y = parte superior; s = alto aproximado.
void bell(int16_t cx, int16_t y, int16_t s);

}  // namespace icons
