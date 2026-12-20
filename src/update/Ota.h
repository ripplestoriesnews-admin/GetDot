// Actualizacion del firmware por WiFi (ArduinoOTA, puerto 8266, con clave).
// Desde el PC: pio run -e ota -t upload   (ver secrets.example.ini)
#pragma once
#include <Arduino.h>
#include <functional>

namespace ota {

struct Hooks {
  std::function<void()> onStart;                 // antes de escribir: liberar memoria, avisar
  std::function<void(const char* error)> onError;  // ha fallado: volver a lo normal
};

void begin(const char* hostname, const char* password, const Hooks& hooks);
void loop();
bool active();  // hay una actualizacion en curso

}  // namespace ota
