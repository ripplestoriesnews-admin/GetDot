#include "transport/WifiLink.h"

#include <ESP8266WiFi.h>
#include <ESP8266WiFiMulti.h>
#include <ESP8266mDNS.h>

namespace {
ESP8266WiFiMulti multi;
// Sin conexion, buscar redes bloquea unos 2-3 s: no mas de una vez cada 20 s
constexpr uint32_t RESCAN_MS = 20000;
constexpr uint32_t CONNECT_MS = 6000;
}  // namespace

void WifiLink::begin(const WifiNet* nets, size_t count, const char* hostname) {
  hostname_ = hostname;
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.hostname(hostname);
  WiFi.setAutoReconnect(true);
  for (size_t i = 0; i < count; i++) {
    if (!nets[i].ssid || !nets[i].ssid[0]) continue;
    multi.addAP(nets[i].ssid, nets[i].pass);
    ssid_ += (ssid_.length() ? ", " : "") + String(nets[i].ssid);
    Serial.printf("[wifi] red conocida: %s\n", nets[i].ssid);
  }
}

bool WifiLink::waitConnected(uint32_t timeoutMs) {
  uint32_t t0 = millis();
  while (millis() - t0 < timeoutMs && multi.run(CONNECT_MS) != WL_CONNECTED) {
    delay(100);
  }
  lastScan_ = millis();
  loop();
  return connected_;
}

bool WifiLink::loop() {
  bool now = WiFi.status() == WL_CONNECTED;
  if (!now && millis() - lastScan_ >= RESCAN_MS) {
    lastScan_ = millis();
    now = multi.run(CONNECT_MS) == WL_CONNECTED;
  }
  if (mdnsStarted_) MDNS.update();
  if (now == connected_) return false;
  connected_ = now;
  if (now) {
    onConnected();
  } else {
    Serial.println("[wifi] conexion perdida, buscando redes conocidas");
  }
  return true;
}

void WifiLink::onConnected() {
  ssid_ = WiFi.SSID();
  Serial.printf("[wifi] conectado a %s, IP %s, %d dBm\n", ssid_.c_str(), ip().c_str(), rssi());
  if (!mdnsStarted_ && MDNS.begin(hostname_.c_str())) {
    MDNS.addService("http", "tcp", 80);
    mdnsStarted_ = true;
    Serial.printf("[wifi] tambien en http://%s.local\n", hostname_.c_str());
  }
}

String WifiLink::ip() const { return WiFi.localIP().toString(); }
int WifiLink::rssi() const { return WiFi.RSSI(); }
