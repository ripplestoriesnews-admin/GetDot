// DOT - firmware modular (fase 1)
// NodeMCU ESP8266 + Waveshare 2.7" e-Paper HAT V2
//
// main.cpp solo conecta los modulos:
//   transporte (JSON) -> protocolo -> maquina de estados -> pantallas
//   botones -> maquina de estados -> protocolo -> transporte
//
// Conexiones: ver config.h y README.md

#include <Arduino.h>
#include "diag/Log.h"

#include "config.h"
#include "display/Display.h"
#include "display/Icons.h"
#include "input/Buttons.h"
#include "leds/Leds.h"
#include "nfc/Nfc.h"
#include "power/Power.h"
#include "protocol/Protocol.h"
#include "screens/Screens.h"
#include "state/StateMachine.h"
#include "transport/HttpLocalTransport.h"
#include "transport/WifiLink.h"
#include "update/Ota.h"
#ifdef MQTT_HOST
#include "transport/MqttTransport.h"
#include "transport/TransportGroup.h"
#endif

namespace {

WifiLink wifi;
HttpLocalTransport httpTransport;
#ifdef MQTT_HOST
// MQTT es el transporte principal; HTTP sigue sirviendo la pagina de pruebas
#ifndef MQTT_CA_CERT
#define MQTT_CA_CERT nullptr
#endif
#ifndef MQTT_USER
#define MQTT_USER nullptr
#define MQTT_PASS nullptr
#endif
MqttTransport mqttTransport({MQTT_HOST, MQTT_PORT, MQTT_USER, MQTT_PASS, MQTT_CA_CERT});
TransportGroup transportGroup(mqttTransport, httpTransport);
Transport& transport = transportGroup;
#else
Transport& transport = httpTransport;
#endif
bool linkUp = false;  // WiFi + transporte
StateMachine sm;
input::Buttons buttons;
uint32_t lastStatusAt = 0;

// Diagnostico de reinicios: motivo del ultimo arranque y minimo de memoria libre
String resetInfo;
uint32_t heapMin = UINT32_MAX;
void trackHeap() {
  uint32_t h = ESP.getFreeHeap();
  if (h < heapMin) heapMin = h;
}

void publishStatus() {
  const Model& m = sm.model();
  proto::Status s;
  s.state = stateName(m.state);
  s.table = m.table;
  s.order = m.hasOrder ? m.order.id : String();
  s.call = m.callActive;
  s.ip = wifi.ip();
  s.transport = transport.name();
  s.rssi = wifi.connected() ? wifi.rssi() : 0;
  s.battery = power::batteryPercent();
  s.batteryMv = power::batteryMv();
  s.adc = power::batteryRaw();
  s.charging = power::batteryCharging();
  s.uptimeS = millis() / 1000;
  s.heap = ESP.getFreeHeap();
  s.heapMin = heapMin;
  s.maxBlock = ESP.getMaxFreeBlockSize();
  s.reset = resetInfo;
  s.nfc = nfc::state();
  s.nfcUrl = nfc::url();
  s.i2c = nfc::bus();
  s.nfcDiag = nfc::diag();
  transport.publishStatus(proto::status(s));
  lastStatusAt = millis();
}

// Efecto de la tira de LEDs segun el estado
leds::Mode ledModeFor(State s) {
  switch (s) {
    case State::Menu:
    case State::Feedback: return leds::Mode::WhitePulse;
    case State::Waiter:  return leds::Mode::BluePulse;
    case State::Charge:
    case State::Partial: return leds::Mode::GreenPulse;
    case State::Paid:    return leds::Mode::GreenSolid;
    default:             return leds::Mode::Off;  // reposo y sin conexion
  }
}

// El NFC solo transmite mientras la pantalla muestra un QR, y lleva ese mismo enlace:
// la carta, la pagina de pago o la valoracion. En el resto de estados el chip queda vacio.
String wantedNfcUrl() {
  const Model& m = sm.model();
  switch (m.state) {
    case State::Menu:
      return m.menu.url;
    case State::Charge:
    case State::Partial:
      return m.order.qr;
    case State::Feedback:
      return m.feedbackUrl;
    default:
      return String();
  }
}

uint32_t nfcRetryAt = 0;

// Escribe la URL en el chip si ha cambiado. Un fallo (movil leyendo) se reintenta.
void syncNfc() {
  if (!nfc::present() || millis() < nfcRetryAt) return;
  String want = wantedNfcUrl();
  if (want == nfc::url()) return;
  nfcRetryAt = nfc::setUrl(want) ? 0 : millis() + 2000;
}

// RSSI suavizado (media movil) para que el icono no baile con cada lectura
float rssiAvg = 0;
bool rssiValid = false;
uint32_t rssiSampleAt = 0;
int shownLevel = -1;  // nivel de WiFi dibujado en pantalla
uint8_t levelChanges = 0;
int shownBatt = -1;    // rayas de bateria dibujadas (+10 si cargando)
uint8_t battChanges = 0;
int battCode(int pct, bool charging) {
  int l = power::batteryLevel(pct);
  return l < 0 ? -1 : l + (charging ? 10 : 0);
}
uint32_t lastRenderAt = 0;

void sampleRssi() {
  if (!wifi.connected()) {
    rssiValid = false;
    return;
  }
  int r = wifi.rssi();
  if (r >= 0) return;  // lectura no valida
  rssiAvg = rssiValid ? rssiAvg * 0.7f + r * 0.3f : r;
  rssiValid = true;
}

void refreshNetInfo() {
  NetInfo n;
  if (!rssiValid) sampleRssi();
  n.rssi = rssiValid ? (int)lroundf(rssiAvg) : 0;
  n.battery = power::batteryPercent();
  n.charging = power::batteryCharging();
  n.ip = wifi.connected() ? wifi.ip() : String();
  n.ssid = wifi.ssid();
  n.hostname = wifi.hostname();
  sm.setNetInfo(n);
}

void renderScreen(bool netOnly) {
  const Model& m = sm.model();
  screens::render(m, netOnly);  // bloquea ~2 s durante el refresco
  shownLevel = icons::wifiLevel(m.net.rssi);
  levelChanges = 0;
  shownBatt = battCode(m.net.battery, m.net.charging);
  battChanges = 0;
  lastRenderAt = millis();
}

// Toma muestras del RSSI y redibuja el indicador cuando el nivel cambia de
// forma estable. Solo en pantallas con cabecera (en reposo no hay icono).
void updateWifiIndicator() {
  if (millis() - rssiSampleAt < cfg::WIFI_SAMPLE_MS) return;
  rssiSampleAt = millis();
  sampleRssi();
  if (!rssiValid || !screens::hasHeader(sm.model().state)) return;
  int level = icons::wifiLevel((int)lroundf(rssiAvg));
  if (level == shownLevel) {
    levelChanges = 0;
    return;
  }
  if (levelChanges < 255) levelChanges++;
  if (levelChanges < cfg::WIFI_STABLE_SAMPLES ||
      millis() - lastRenderAt < cfg::WIFI_REDRAW_MIN_MS) {
    return;
  }
  Serial.printf("[wifi] nivel %d -> %d (%.0f dBm)\n", shownLevel, level, rssiAvg);
  refreshNetInfo();
  renderScreen(true);
}

// Mide la bateria y redibuja la cabecera si cambian las rayas o la carga. Enchufar
// o desenchufar se ve enseguida; las rayas, tras varias muestras iguales.
void updateBatteryIndicator() {
  if (!power::sampleBattery()) return;
  if (!screens::hasHeader(sm.model().state)) return;
  int code = battCode(power::batteryPercent(), power::batteryCharging());
  if (code == shownBatt) {
    battChanges = 0;
    return;
  }
  bool chargeFlip = (code >= 10) != (shownBatt >= 10);
  if (battChanges < 255) battChanges++;
  if (!chargeFlip && battChanges < cfg::BATT_STABLE_SAMPLES) return;
  diag::log("bateria %d -> %d, %d mV", shownBatt, code, power::batteryMv());
  refreshNetInfo();
  renderScreen(true);
}

void onButton(const input::ButtonEvent& e) {
  transport.publishEvent(proto::buttonEvent(e.key, e.longPress));
  if (e.key == cfg::KEY_MAIN && !e.longPress) {
    const Model& m = sm.model();
    switch (sm.mainButton()) {
      case StateMachine::ButtonAction::MenuShown:
        transport.publishEvent(proto::simpleEvent("menu_shown", m.table));
        break;
      case StateMachine::ButtonAction::BillRequest:
        transport.publishEvent(proto::simpleEvent("bill_request", m.table, "dot"));
        break;
      case StateMachine::ButtonAction::WaiterCall:
        transport.publishEvent(proto::waiterCall(m.table, m.hasOrder ? m.order.id : String()));
        break;
      default:
        break;
    }
  } else if (e.key == cfg::KEY_SLEEP && e.longPress) {
    Serial.println("[energia] apagar: pendiente (fase 6)");
  }
}

bool onMessage(const char* json, size_t len, String& reply) {
  proto::Command cmd;
  if (!proto::parse(json, len, cmd, reply)) {
    Serial.printf("[cmd] rechazado: %s\n", reply.c_str());
    return false;
  }
  if (cmd.type == proto::CmdType::RequestBill) {
    // Desde la web: el Dot lo muestra y avisa al TPV por el mismo camino que el boton
    if (sm.billRequest()) {
      const char* src = cmd.source.length() ? cmd.source.c_str() : "web";
      transport.publishEvent(proto::simpleEvent("bill_request", sm.model().table, src));
    }
    return true;
  }
  if (cmd.type == proto::CmdType::CallWaiter) {
    // Desde la web: igual que el boton del Dot fuera de la carta
    if (sm.waiterCall()) {
      const Model& m = sm.model();
      const char* src = cmd.source.length() ? cmd.source.c_str() : "web";
      transport.publishEvent(proto::waiterCall(m.table, m.hasOrder ? m.order.id : String(), src));
    }
    return true;
  }
  if (cmd.type == proto::CmdType::CancelWaiter) {
    if (sm.cancelWaiter()) {
      const char* src = cmd.source.length() ? cmd.source.c_str() : "web";
      transport.publishEvent(proto::simpleEvent("waiter_cancel", sm.model().table, src));
    }
    return true;
  }
  if (cmd.type == proto::CmdType::DebugButton) {
    onButton({cmd.key, cmd.longPress});
    return true;
  }
  if (!sm.apply(cmd, reply)) {
    Serial.printf("[cmd] no aplicado: %s\n", reply.c_str());
    return false;
  }
  return true;
}

}  // namespace

void setup() {
  // RX se usa como boton (KEY4), asi que el puerto serie solo transmite
  Serial.begin(115200, SERIAL_8N1, SERIAL_TX_ONLY);
  delay(200);
  Serial.printf("\n\nDOT %s arrancando\n", cfg::DOT_ID);
  // Motivo del reinicio anterior; con excepcion, tambien su codigo y direccion
  resetInfo = ESP.getResetReason();
  const rst_info* ri = ESP.getResetInfoPtr();
  if (ri && (ri->reason == REASON_EXCEPTION_RST || ri->reason == REASON_SOFT_WDT_RST || ri->reason == REASON_WDT_RST)) {
    char b[48];
    snprintf(b, sizeof(b), " exc=%u epc=0x%08x", ri->exccause, ri->epc1);
    resetInfo += b;
  }
  diag::log("arranque: %s", resetInfo.c_str());
  bool chipWdt = ri && (ri->reason == REASON_EXCEPTION_RST || ri->reason == REASON_SOFT_WDT_RST || ri->reason == REASON_WDT_RST);
  String hang = diag::hangReport(chipWdt);
  if (hang.length()) {
    diag::log("antes: %s", hang.c_str());
    resetInfo += " | " + hang;
  }

  buttons.begin(onButton);
  leds::begin();
  gfx::begin();
  sm.begin(cfg::DEFAULT_TABLE);
  nfc::begin();

  // Red principal + redes extra opcionales de secrets.h (WIFI_EXTRA)
  static const WifiNet nets[] = {
      {WIFI_SSID, WIFI_PASS},
#ifdef WIFI_EXTRA
      WIFI_EXTRA
#endif
  };
  wifi.begin(nets, sizeof(nets) / sizeof(nets[0]), cfg::HOSTNAME);
  power::begin();
  power::sampleBattery(true);
  bool ok = wifi.waitConnected(cfg::WIFI_CONNECT_TIMEOUT_MS);
  refreshNetInfo();
  sm.setConnected(ok, /*immediate=*/true);
  linkUp = ok;  // con MQTT, el primer loop() lo corrige mientras conecta

  transport.begin(onMessage);
  publishStatus();

#ifdef OTA_PASS
  ota::begin(cfg::HOSTNAME, OTA_PASS,
             {[]() {
                // Libera la memoria del TLS y avisa a las web apps antes de escribir
                leds::off();
                transport.stop();
                screens::updating();
              },
              [](const char*) {
                // Fallo a medias: reiniciar deja todo limpio con el firmware actual
                delay(500);
                ESP.restart();
              }});
#endif
  diag::startWatchdog();
}

void loop() {
#ifdef OTA_PASS
  diag::phase(diag::P_OTA);
  ota::loop();  // durante una subida bloquea aqui hasta terminar
#endif
  diag::phase(diag::P_WIFI);
  wifi.loop();
  diag::phase(diag::P_MQTT);
  transport.loop();
  trackHeap();
  bool link = wifi.connected() && transport.connected();
  if (link != linkUp) {
    linkUp = link;
    diag::log("enlace %s, RAM %u", link ? "conectado" : "desconectado", ESP.getFreeHeap());
    refreshNetInfo();
    sm.setConnected(link);  // con periodo de gracia: cortes breves no se ven
    publishStatus();
  }
  diag::phase(diag::P_BUTTONS);
  buttons.poll();
  sm.tick();

  // Antes de dibujar: asi los LEDs y el NFC ya estan listos cuando aparece la pantalla
  diag::phase(diag::P_LEDS);
  leds::setMode(ledModeFor(sm.model().state));
  leds::loop();
  String nfcBefore = nfc::url();
  bool nfcWas = nfc::present();
  diag::phase(diag::P_NFC);
  nfc::poll();
  syncNfc();

  diag::phase(diag::P_SCREEN);
  if (sm.takeDirty()) {
    refreshNetInfo();
    renderScreen(false);
  } else {
    updateWifiIndicator();
    updateBatteryIndicator();
  }
  diag::phase(diag::P_STATUS);
  if (sm.takeStateChanged() || nfc::url() != nfcBefore || nfc::present() != nfcWas ||
      millis() - lastStatusAt >= cfg::STATUS_EVERY_MS) {
    publishStatus();
  }

  // Reposo: WiFi en light sleep y pausa corta para que la CPU duerma
  diag::phase(diag::P_IDLE);
  power::idleLoop(sm.model().state == State::Idle);
  diag::loopDone();
}
