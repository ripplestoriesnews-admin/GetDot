#include "update/Ota.h"

#include <ArduinoOTA.h>

namespace ota {

namespace {
bool active_ = false;
Hooks hooks_;
int lastPct_ = -1;
}  // namespace

void begin(const char* hostname, const char* password, const Hooks& hooks) {
  hooks_ = hooks;
  ArduinoOTA.setHostname(hostname);
  ArduinoOTA.setPassword(password);
  ArduinoOTA.setRebootOnSuccess(true);
  ArduinoOTA.onStart([]() {
    active_ = true;
    lastPct_ = -1;
    Serial.println("[ota] actualizacion recibida, empezando");
    if (hooks_.onStart) hooks_.onStart();
  });
  ArduinoOTA.onProgress([](unsigned int done, unsigned int total) {
    int pct = total ? (int)(100ULL * done / total) : 0;
    if (pct / 10 != lastPct_ / 10) Serial.printf("[ota] %d %%\n", pct);
    lastPct_ = pct;
  });
  ArduinoOTA.onEnd([]() { Serial.println("[ota] completada, reiniciando"); });
  ArduinoOTA.onError([](ota_error_t e) {
    const char* msg = e == OTA_AUTH_ERROR      ? "clave incorrecta"
                      : e == OTA_BEGIN_ERROR   ? "no cabe o no se pudo empezar"
                      : e == OTA_CONNECT_ERROR ? "no se pudo conectar con el PC"
                      : e == OTA_RECEIVE_ERROR ? "fallo al recibir"
                                               : "fallo al terminar";
    Serial.printf("[ota] error: %s\n", msg);
    bool wasActive = active_;
    active_ = false;
    // Un error de clave llega antes de onStart: no hay nada que deshacer
    if (wasActive && hooks_.onError) hooks_.onError(msg);
  });
  // mDNS ya lo gestiona WifiLink (dot.local)
  ArduinoOTA.begin(false);
  Serial.printf("[ota] esperando actualizaciones en %s.local:8266\n", hostname);
}

void loop() { ArduinoOTA.handle(); }

bool active() { return active_; }

}  // namespace ota
