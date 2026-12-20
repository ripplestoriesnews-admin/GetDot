#include "input/Buttons.h"

namespace input {

void Buttons::begin(Handler h) {
  h_ = h;
  for (uint8_t i = 0; i < cfg::BTN_COUNT; i++) {
    if (cfg::BTN_PINS[i] != cfg::NO_PIN) pinMode(cfg::BTN_PINS[i], INPUT_PULLUP);
  }
  startedAt_ = millis();
}

void Buttons::emit(uint8_t i, bool longPress, uint32_t pressedAt) {
  // Ignora lo que empezo durante el arranque (KEY4/RX se mueve al abrir el USB)
  if (pressedAt - startedAt_ < cfg::BTN_BOOT_IGNORE_MS) return;
  Serial.printf("[boton] KEY%u %s\n", i + 1, longPress ? "larga" : "corta");
  if (h_) h_({(uint8_t)(i + 1), longPress});
}

void Buttons::poll() {
  uint32_t now = millis();
  for (uint8_t i = 0; i < cfg::BTN_COUNT; i++) {
    if (cfg::BTN_PINS[i] == cfg::NO_PIN) continue;
    Btn& b = b_[i];
    bool raw = digitalRead(cfg::BTN_PINS[i]) == LOW;
    if (raw != b.raw) {
      b.raw = raw;
      b.changedAt = now;
      continue;
    }
    if (raw != b.down && now - b.changedAt >= cfg::BTN_DEBOUNCE_MS) {
      b.down = raw;
      if (raw) {
        b.pressedAt = now;
        b.longFired = false;
      } else if (!b.longFired) {
        emit(i, false, b.pressedAt);
      }
    }
    if (b.down && !b.longFired && now - b.pressedAt >= cfg::BTN_LONG_MS) {
      b.longFired = true;
      emit(i, true, b.pressedAt);
    }
  }
}

}  // namespace input
