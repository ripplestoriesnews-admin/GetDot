// Interfaz comun de transporte. El transporte solo mueve JSON: no interpreta
// los mensajes. "Conectar" la web app = cambiar la implementacion.
//   HttpLocalTransport: servidor HTTP en el DOT (fase 1, pruebas en local)
//   MqttTransport:      broker en la nube (fase 3)
#pragma once
#include <Arduino.h>
#include <functional>

class Transport {
 public:
  // Recibe un mensaje JSON. Devuelve true si se ha aceptado; reply lleva el
  // error en caso contrario (los transportes sin respuesta lo ignoran).
  using MessageHandler = std::function<bool(const char* json, size_t len, String& reply)>;

  virtual ~Transport() {}
  virtual void begin(MessageHandler handler) = 0;
  virtual void loop() = 0;
  virtual const char* name() const = 0;
  // Enlace con las web apps disponible (ademas del WiFi).
  virtual bool connected() const = 0;

  // Evento puntual (MQTT: dot/<id>/evt)
  virtual void publishEvent(const String& json) = 0;
  // Ultimo estado conocido (MQTT: dot/<id>/status, mensaje retenido)
  virtual void publishStatus(const String& json) = 0;
  // Suelta la conexion y no reintenta (p. ej. durante una actualizacion OTA)
  virtual void stop() {}
};
