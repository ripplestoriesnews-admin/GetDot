#include "transport/HttpLocalTransport.h"

#include "diag/Log.h"
#include "display/Display.h"
#include "transport/TestPage.h"

void HttpLocalTransport::begin(MessageHandler handler) {
  handler_ = handler;

  server_.on("/", HTTP_GET, [this]() { server_.send_P(200, "text/html", TEST_PAGE); });
  server_.on("/cmd", HTTP_POST, [this]() { handleCmd(); });
  server_.on("/evt", HTTP_GET, [this]() { handleEvt(); });
  // Registro de eventos (diagnostico a distancia)
  server_.on("/log", HTTP_GET, [this]() {
    cors();
    server_.send(200, "text/plain; charset=utf-8", diag::dump());
  });
  // Copia de la pantalla e-ink como imagen PBM (P4): para documentar y depurar
  server_.on("/screen.pbm", HTTP_GET, [this]() {
    uint16_t w, h;
    size_t len;
    const uint8_t* buf = gfx::frameBuffer(w, h, len);
    String head = "P4\n" + String(w) + " " + String(h) + "\n";
    cors();
    server_.setContentLength(head.length() + len);
    server_.send(200, "image/x-portable-bitmap", "");
    server_.sendContent(head);
    // En PBM 1 = negro; en GxEPD2 1 = blanco: se invierte por trozos
    uint8_t chunk[256];
    for (size_t i = 0; i < len; i += sizeof(chunk)) {
      size_t n = min(sizeof(chunk), len - i);
      for (size_t k = 0; k < n; k++) chunk[k] = ~buf[i + k];
      server_.sendContent(reinterpret_cast<const char*>(chunk), n);
    }
  });
  server_.onNotFound([this]() {
    cors();
    if (server_.method() == HTTP_OPTIONS) {
      server_.send(204);
    } else {
      server_.send(404, "text/plain", "No encontrado");
    }
  });
  server_.begin();
  Serial.println("[http] servidor en el puerto 80");
}

void HttpLocalTransport::loop() {
  diag::phase(diag::P_HTTP);
  server_.handleClient();
}

void HttpLocalTransport::cors() {
  server_.sendHeader("Access-Control-Allow-Origin", "*");
  server_.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  server_.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

void HttpLocalTransport::handleCmd() {
  cors();
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"ok\":false,\"error\":\"Sin cuerpo\"}");
    return;
  }
  const String& body = server_.arg("plain");
  Serial.printf("[http] <- %s\n", body.c_str());
  String reply;
  bool ok = handler_ && handler_(body.c_str(), body.length(), reply);
  if (ok) {
    server_.send(200, "application/json", "{\"ok\":true}");
  } else {
    reply.replace("\\", "\\\\");
    reply.replace("\"", "\\\"");
    server_.send(400, "application/json", "{\"ok\":false,\"error\":\"" + reply + "\"}");
  }
}

void HttpLocalTransport::handleEvt() {
  cors();
  uint32_t since = server_.hasArg("since") ? strtoul(server_.arg("since").c_str(), nullptr, 10) : 0;
  String out;
  out.reserve(256 + status_.length());
  out = "{\"seq\":";
  out += seq_;
  out += ",\"status\":";
  out += status_.length() ? status_ : String("null");
  out += ",\"events\":[";
  bool first = true;
  // Recorre la cola en orden de seq
  for (uint32_t s = (seq_ > QUEUE ? seq_ - QUEUE + 1 : 1); s <= seq_; s++) {
    const Event& e = events_[s % QUEUE];
    if (e.seq != s || s <= since) continue;
    if (!first) out += ',';
    out += e.json;
    first = false;
  }
  out += "]}";
  server_.send(200, "application/json", out);
}

void HttpLocalTransport::publishEvent(const String& json) {
  seq_++;
  Event& e = events_[seq_ % QUEUE];
  e.seq = seq_;
  e.json = json;
  Serial.printf("[http] -> evento %lu: %s\n", (unsigned long)seq_, json.c_str());
}

void HttpLocalTransport::publishStatus(const String& json) { status_ = json; }
