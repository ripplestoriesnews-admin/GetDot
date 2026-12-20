// Botones KEY1-KEY4: antirrebote, pulsacion corta y larga.
// La corta se emite al soltar; la larga, al cumplirse BTN_LONG_MS sin soltar.
#pragma once
#include <Arduino.h>

#include "config.h"

namespace input {

struct ButtonEvent {
  uint8_t key;     // 1-4
  bool longPress;
};

class Buttons {
 public:
  using Handler = void (*)(const ButtonEvent&);
  void begin(Handler h);
  void poll();

 private:
  struct Btn {
    bool raw = false;   // lectura actual (true = pulsado)
    bool down = false;  // estado estable tras el antirrebote
    bool longFired = false;
    uint32_t changedAt = 0, pressedAt = 0;
  };
  void emit(uint8_t i, bool longPress, uint32_t pressedAt);

  Btn b_[cfg::BTN_COUNT];
  Handler h_ = nullptr;
  uint32_t startedAt_ = 0;
};

}  // namespace input
