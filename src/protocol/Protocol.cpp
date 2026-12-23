#include "protocol/Protocol.h"

#include <ArduinoJson.h>

#include "config.h"

namespace proto {

namespace {

CmdType typeFromString(const char* t) {
  if (!t) return CmdType::Unknown;
  if (!strcmp(t, "show_charge")) return CmdType::ShowCharge;
  if (!strcmp(t, "show_menu")) return CmdType::ShowMenu;
  if (!strcmp(t, "set_menu")) return CmdType::SetMenu;
  if (!strcmp(t, "request_bill")) return CmdType::RequestBill;
  if (!strcmp(t, "call_waiter")) return CmdType::CallWaiter;
  if (!strcmp(t, "cancel_waiter")) return CmdType::CancelWaiter;
  if (!strcmp(t, "payment_update")) return CmdType::PaymentUpdate;
  if (!strcmp(t, "payment_done")) return CmdType::PaymentDone;
  if (!strcmp(t, "reset")) return CmdType::Reset;
  if (!strcmp(t, "waiter_ack")) return CmdType::WaiterAck;
  if (!strcmp(t, "debug_button")) return CmdType::DebugButton;
  return CmdType::Unknown;
}

String str(JsonVariantConst v) {
  if (v.is<const char*>()) return String(v.as<const char*>());
  if (v.is<long>()) return String(v.as<long>());
  return String();
}

int32_t cents(JsonVariantConst v) {
  return v.is<long>() ? (int32_t)v.as<long>() : NONE;
}

}  // namespace

bool parse(const char* json, size_t len, Command& out, String& error) {
  JsonDocument doc;
  DeserializationError e = deserializeJson(doc, json, len);
  if (e) {
    error = String("JSON no valido: ") + e.c_str();
    return false;
  }
  out = Command();
  const char* t = doc["type"];
  out.type = typeFromString(t);
  out.order = str(doc["order"]);
  out.table = str(doc["table"]);
  out.title = str(doc["title"]);
  out.qr = str(doc["qr"]);
  out.footer = str(doc["footer"]);
  out.qrTitle = str(doc["qr_title"]);
  out.source = str(doc["source"]);
  out.feedback = str(doc["feedback"]);
  JsonArrayConst detail = doc["detail"];
  for (size_t i = 0; i < 2 && i < detail.size(); i++) out.detail[i] = str(detail[i]);
  out.total = cents(doc["total"]);
  out.paid = cents(doc["paid"]);
  out.pending = cents(doc["pending"]);
  out.amount = cents(doc["amount"]);
  out.shares = cents(doc["shares"]);
  out.sharesPaid = cents(doc["shares_paid"]);
  out.key = doc["key"] | 0;
  out.longPress = doc["long"] | false;

  switch (out.type) {
    case CmdType::Unknown:
      error = String("Tipo desconocido: ") + (t ? t : "(sin type)");
      return false;
    case CmdType::ShowCharge:
      if (out.total < 0) { error = "show_charge necesita total (centimos)"; return false; }
      if (!out.qr.length()) { error = "show_charge necesita qr"; return false; }
      break;
    case CmdType::PaymentUpdate:
      if (out.paid < 0 || out.pending < 0) {
        error = "payment_update necesita paid y pending (centimos)";
        return false;
      }
      break;
    case CmdType::DebugButton:
      if (out.key < 1 || out.key > cfg::BTN_COUNT) { error = "key debe ser 1-4"; return false; }
      break;
    default:
      break;
  }
  return true;
}

String waiterCall(const String& table, const String& order, const char* source) {
  JsonDocument doc;
  doc["type"] = "waiter_call";
  doc["dot"] = cfg::DOT_ID;
  doc["table"] = table;
  if (order.length()) doc["order"] = order;
  if (source) doc["source"] = source;
  String out;
  serializeJson(doc, out);
  return out;
}

String simpleEvent(const char* type, const String& table, const char* source) {
  JsonDocument doc;
  doc["type"] = type;
  doc["dot"] = cfg::DOT_ID;
  doc["table"] = table;
  if (source) doc["source"] = source;
  String out;
  serializeJson(doc, out);
  return out;
}

String buttonEvent(uint8_t key, bool longPress) {
  JsonDocument doc;
  doc["type"] = "button";
  doc["dot"] = cfg::DOT_ID;
  doc["key"] = key;
  doc["long"] = longPress;
  String out;
  serializeJson(doc, out);
  return out;
}

String status(const Status& s) {
  JsonDocument doc;
  doc["type"] = "status";
  doc["dot"] = cfg::DOT_ID;
  doc["state"] = s.state;
  doc["table"] = s.table;
  doc["order"] = s.order;
  doc["call"] = s.call;
  doc["ip"] = s.ip;
  doc["rssi"] = s.rssi;
  doc["battery"] = s.battery;
  if (s.batteryMv >= 0) doc["batteryMv"] = s.batteryMv;
  if (s.adc >= 0) doc["adc"] = s.adc;
  if (s.batteryMv >= 0) doc["charging"] = s.charging;
  doc["uptime"] = s.uptimeS;
  doc["heap"] = s.heap;
  doc["heapMin"] = s.heapMin;
  doc["maxBlock"] = s.maxBlock;
  doc["reset"] = s.reset;
  doc["transport"] = s.transport;
  doc["waiterKey"] = cfg::KEY_MAIN;
  doc["nfc"] = s.nfc;
  if (s.nfcUrl.length()) doc["nfcUrl"] = s.nfcUrl;
  if (strcmp(s.nfc.c_str(), "ok") != 0) doc["i2c"] = s.i2c;
  if (s.nfcDiag.length()) doc["nfcDiag"] = s.nfcDiag;
  String out;
  serializeJson(doc, out);
  return out;
}

}  // namespace proto
