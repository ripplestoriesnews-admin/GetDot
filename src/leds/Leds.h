// Tira de LEDs WS2812B: un efecto por estado del DOT (carta, camarero, cobro, pagado).
#pragma once
#include <Arduino.h>

namespace leds {

enum class Mode : uint8_t {
  Off,
  WhitePulse,  // carta
  BluePulse,   // llamando al camarero / cuenta solicitada
  GreenPulse,  // cobro y pago parcial
  GreenSolid,  // pagado
};

void begin();
void setMode(Mode m);  // sin efecto si ya esta en ese modo
void off();            // apaga ya (por ejemplo, durante una actualizacion)
void loop();           // llamar a menudo: anima el efecto

}  // namespace leds
