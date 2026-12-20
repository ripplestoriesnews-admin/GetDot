// Conexion WiFi y mDNS, compartida por todos los transportes.
// Admite varias redes: se conecta a la conocida con mejor senal y, si la
// pierde, vuelve a buscar entre todas.
#pragma once
#include <Arduino.h>

struct WifiNet {
  const char* ssid;
  const char* pass;
};

class WifiLink {
 public:
  void begin(const WifiNet* nets, size_t count, const char* hostname);
  // Espera a la primera conexion, como mucho timeoutMs. Devuelve si conecto.
  bool waitConnected(uint32_t timeoutMs);
  // Devuelve true si la conexion ha cambiado desde la ultima llamada.
  bool loop();

  bool connected() const { return connected_; }
  String ip() const;
  int rssi() const;
  // Red actual o, sin conexion, la ultima usada (o las conocidas)
  String ssid() const { return ssid_; }
  String hostname() const { return hostname_; }

 private:
  void onConnected();
  String ssid_, hostname_;
  bool connected_ = false;
  bool mdnsStarted_ = false;
  uint32_t lastScan_ = 0;
};
