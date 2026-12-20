// Usa dos transportes a la vez: el principal (MQTT) decide si hay conexion;
// el secundario (HTTP local) mantiene la pagina de pruebas funcionando.
// Los comandos llegan por cualquiera de los dos y los eventos salen por ambos.
#pragma once
#include "transport/Transport.h"

class TransportGroup : public Transport {
 public:
  TransportGroup(Transport& primary, Transport& secondary) : a_(primary), b_(secondary) {}

  void begin(MessageHandler h) override {
    a_.begin(h);
    b_.begin(h);
  }
  void loop() override {
    a_.loop();
    b_.loop();
  }
  const char* name() const override { return a_.name(); }
  bool connected() const override { return a_.connected(); }
  void publishEvent(const String& json) override {
    a_.publishEvent(json);
    b_.publishEvent(json);
  }
  void publishStatus(const String& json) override {
    a_.publishStatus(json);
    b_.publishStatus(json);
  }
  void stop() override {
    a_.stop();
    b_.stop();
  }

 private:
  Transport& a_;
  Transport& b_;
};
