// Transporte HTTP local: el DOT hace de servidor en la red WiFi.
//   GET  /             pagina de pruebas (simula la app TPV y la de pago)
//   POST /cmd          mensaje JSON hacia el DOT
//   GET  /evt?since=N  eventos desde el DOT con seq > N, y el ultimo status
// Las respuestas llevan CORS abierto para poder probar web apps alojadas fuera.
#pragma once
#include <ESP8266WebServer.h>

#include "transport/Transport.h"

class HttpLocalTransport : public Transport {
 public:
  explicit HttpLocalTransport(uint16_t port = 80) : server_(port) {}

  void begin(MessageHandler handler) override;
  void loop() override;
  const char* name() const override { return "http"; }
  bool connected() const override { return true; }  // basta con el WiFi
  void publishEvent(const String& json) override;
  void publishStatus(const String& json) override;

 private:
  static constexpr uint8_t QUEUE = 12;
  struct Event {
    uint32_t seq = 0;
    String json;
  };

  void cors();
  void handleCmd();
  void handleEvt();

  ESP8266WebServer server_;
  MessageHandler handler_;
  Event events_[QUEUE];
  uint32_t seq_ = 0;
  String status_;
};
