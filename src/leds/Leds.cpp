#include "leds/Leds.h"

#include <Adafruit_NeoPixel.h>
#include <math.h>

#include "config.h"

namespace leds {

namespace {

Adafruit_NeoPixel strip(cfg::LED_COUNT, cfg::PIN_LEDS, NEO_GRB + NEO_KHZ800);
Mode mode_ = Mode::Off;
uint32_t modeSince_ = 0, lastFrame_ = 0;
uint32_t shown_ = 0xFFFFFFFF;  // ultimo color enviado: solo se envia si cambia
bool ready_ = false;

constexpr float MIN_LEVEL = 0.06f;  // el pulso nunca baja de aqui (no llega a apagarse)

void show(uint8_t r, uint8_t g, uint8_t b) {
  uint32_t c = strip.Color(r, g, b);
  if (c == shown_) return;
  shown_ = c;
  for (uint8_t i = 0; i < cfg::LED_COUNT; i++) strip.setPixelColor(i, c);
  strip.show();
}

// Respiracion: sube y baja suave; empieza en el minimo al entrar en el modo
void pulse(uint8_t r, uint8_t g, uint8_t b, uint32_t periodMs) {
  float phase = (float)((millis() - modeSince_) % periodMs) / periodMs;
  float wave = 0.5f - 0.5f * cosf(phase * 2.0f * (float)M_PI);  // 0..1
  float level = MIN_LEVEL + (1.0f - MIN_LEVEL) * wave * wave;    // el cuadrado se ve mas natural
  float k = level * cfg::LED_MAX_BRIGHTNESS / 255.0f;
  show(r * k, g * k, b * k);
}

}  // namespace

void begin() {
  if (!cfg::LEDS_ENABLED) return;
  strip.begin();
  strip.clear();
  strip.show();
  ready_ = true;
}

void setMode(Mode m) {
  if (m == mode_) return;
  mode_ = m;
  modeSince_ = millis();
  lastFrame_ = 0;  // dibuja el primer fotograma ya
}

void off() {
  if (!ready_) return;
  mode_ = Mode::Off;
  shown_ = 0xFFFFFFFF;
  show(0, 0, 0);
}

void loop() {
  if (!ready_) return;
  uint32_t now = millis();
  if (now - lastFrame_ < 25) return;  // unos 40 fotogramas por segundo
  lastFrame_ = now;
  switch (mode_) {
    case Mode::Off:        show(0, 0, 0); break;
    case Mode::WhitePulse: pulse(255, 255, 255, cfg::LED_PERIOD_VERY_SLOW_MS); break;
    case Mode::BluePulse:  pulse(0, 0, 255, cfg::LED_PERIOD_SLOW_MS); break;
    case Mode::GreenPulse: pulse(0, 255, 0, cfg::LED_PERIOD_SLOW_MS); break;
    case Mode::GreenSolid: show(0, (uint8_t)cfg::LED_MAX_BRIGHTNESS, 0); break;
  }
}

}  // namespace leds
