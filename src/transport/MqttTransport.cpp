#include "transport/MqttTransport.h"
#include "diag/Log.h"

#include <time.h>

#include "config.h"

namespace {
constexpr uint32_t BACKOFF_MIN_MS = 2000;
constexpr uint32_t BACKOFF_MAX_MS = 30000;
constexpr uint16_t MQTT_BUFFER = 1024;  // show_charge ocupa ~350 bytes
}  // namespace

void MqttTransport::begin(MessageHandler handler) {
  handler_ = handler;
  String base = String("dot/") + cfg::DOT_ID + "/";
  tCmd_ = base + "cmd";
  tEvt_ = base + "evt";
  tStatus_ = base + "status";
  tOnline_ = base + "online";
  clientId_ = String(cfg::DOT_ID) + "-" + String(ESP.getChipId(), HEX);

  if (s_.caCert) {
    ca_ = new BearSSL::X509List(s_.caCert);
    net_.setTrustAnchors(ca_);
    // Para validar el certificado hace falta la hora
    configTime(0, 0, "pool.ntp.org", "time.google.com");
  } else {
    net_.setInsecure();
    Serial.println("[mqtt] AVISO: sin MQTT_CA_CERT, no se verifica el servidor");
  }

  mqtt_.setServer(s_.host, s_.port);
  mqtt_.setBufferSize(MQTT_BUFFER);
  mqtt_.setKeepAlive(30);
  mqtt_.setCallback([this](char* t, uint8_t* p, unsigned int n) { onMessage(t, p, n); });
}

bool MqttTransport::timeReady() const { return !s_.caCert || time(nullptr) > 1700000000; }

bool MqttTransport::connect() {
  if (!timeReady()) {
    Serial.println("[mqtt] esperando la hora (NTP) para validar el certificado");
    return false;
  }
  static bool probed = false;
  if (!probed) {
    // Si el broker acepta fragmentos pequenos, TLS gasta mucha menos RAM
    probed = true;
    bool mfln = BearSSL::WiFiClientSecure::probeMaxFragmentLength(s_.host, s_.port, 1024);
    Serial.printf("[mqtt] fragmento TLS de 1 KB %s\n", mfln ? "admitido" : "no admitido");
    if (mfln) net_.setBufferSizes(1024, 1024);
  }

  uint32_t heapBefore = ESP.getFreeHeap();
  uint32_t t0 = millis();
  Serial.printf("[mqtt] conectando a %s:%u como %s\n", s_.host, s_.port, clientId_.c_str());
  bool ok = mqtt_.connect(clientId_.c_str(), s_.user, s_.pass, tOnline_.c_str(), 1, true, "0");
  if (!ok) {
    char err[80] = "";
    net_.getLastSSLError(err, sizeof(err));
    diag::log("mqtt fallo %d %s, RAM %u", mqtt_.state(), err, ESP.getFreeHeap());
    return false;
  }
  diag::log("mqtt ok %lums, RAM %u->%u blq %u", millis() - t0, heapBefore, ESP.getFreeHeap(),
            ESP.getMaxFreeBlockSize());
  mqtt_.subscribe(tCmd_.c_str(), 1);
  mqtt_.publish(tOnline_.c_str(), "1", true);
  if (lastStatus_.length()) mqtt_.publish(tStatus_.c_str(), lastStatus_.c_str(), true);
  return true;
}

void MqttTransport::loop() {
  if (stopped_) return;
  if (WiFi.status() != WL_CONNECTED) {
    if (connected_) Serial.println("[mqtt] desconectado (sin WiFi)");
    connected_ = false;
    return;
  }
  if (mqtt_.connected()) {
    mqtt_.loop();
    connected_ = true;
    return;
  }
  if (connected_) {
    diag::log("mqtt perdido %d, RAM %u", mqtt_.state(), ESP.getFreeHeap());
    connected_ = false;
    backoff_ = 0;
  }
  if (millis() - lastAttempt_ < backoff_) return;
  lastAttempt_ = millis();
  diag::phase(diag::P_MQTT_CONNECT);
  connected_ = connect();
  diag::phase(diag::P_MQTT);
  backoff_ = connected_ ? 0 : constrain(backoff_ * 2, BACKOFF_MIN_MS, BACKOFF_MAX_MS);
}

void MqttTransport::stop() {
  stopped_ = true;
  if (mqtt_.connected()) {
    // Una desconexion limpia no dispara el LWT: avisamos a mano
    mqtt_.publish(tOnline_.c_str(), "0", true);
    mqtt_.disconnect();
  }
  net_.stop();
  connected_ = false;
  Serial.println("[mqtt] detenido");
}

void MqttTransport::onMessage(char* topic, uint8_t* payload, unsigned int len) {
  if (tCmd_ != topic) return;
  Serial.printf("[mqtt] <- %.*s\n", (int)len, (const char*)payload);
  // Copia: el buffer de PubSubClient se reutiliza si se publica desde aqui
  String json;
  json.concat((const char*)payload, len);
  String reply;
  if (handler_ && !handler_(json.c_str(), json.length(), reply)) {
    reply.replace("\\", "\\\\");
    reply.replace("\"", "\\\"");
    publishEvent(String("{\"type\":\"error\",\"dot\":\"") + cfg::DOT_ID + "\",\"error\":\"" + reply + "\"}");
  }
}

void MqttTransport::publishEvent(const String& json) {
  if (!mqtt_.connected()) {
    Serial.printf("[mqtt] evento perdido (sin conexion): %s\n", json.c_str());
    return;
  }
  mqtt_.publish(tEvt_.c_str(), json.c_str(), false);
  Serial.printf("[mqtt] -> %s\n", json.c_str());
}

void MqttTransport::publishStatus(const String& json) {
  lastStatus_ = json;
  if (mqtt_.connected()) mqtt_.publish(tStatus_.c_str(), json.c_str(), true);
}
