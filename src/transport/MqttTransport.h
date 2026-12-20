// Transporte MQTT con TLS (broker en la nube, p. ej. EMQX Cloud Serverless).
// Topicos:
//   dot/<id>/cmd     hacia el DOT (suscrito)
//   dot/<id>/evt     eventos desde el DOT
//   dot/<id>/status  ultimo estado (retenido)
//   dot/<id>/online  "1" conectado / "0" (testamento MQTT, retenido)
// Datos de conexion en secrets.h: MQTT_HOST, MQTT_PORT, MQTT_USER, MQTT_PASS
// y, opcional, MQTT_CA_CERT (PEM). Sin certificado no se verifica el servidor.
#pragma once
#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <WiFiClientSecureBearSSL.h>

#include "transport/Transport.h"

class MqttTransport : public Transport {
 public:
  struct Settings {
    const char* host;
    uint16_t port;
    const char* user;  // nullptr = anonimo
    const char* pass;
    const char* caCert;  // PEM o nullptr
  };

  explicit MqttTransport(const Settings& s) : s_(s), mqtt_(net_) {}

  void begin(MessageHandler handler) override;
  void loop() override;
  const char* name() const override { return "mqtt"; }
  bool connected() const override { return connected_; }
  void publishEvent(const String& json) override;
  void publishStatus(const String& json) override;
  void stop() override;

 private:
  bool connect();
  void onMessage(char* topic, uint8_t* payload, unsigned int len);
  bool timeReady() const;

  Settings s_;
  BearSSL::WiFiClientSecure net_;
  BearSSL::X509List* ca_ = nullptr;
  PubSubClient mqtt_;
  MessageHandler handler_;
  String clientId_, tCmd_, tEvt_, tStatus_, tOnline_;
  String lastStatus_;
  uint32_t lastAttempt_ = 0;
  uint32_t backoff_ = 0;
  bool connected_ = false;
  bool stopped_ = false;
};
