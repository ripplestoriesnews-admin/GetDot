#include "nfc/Nfc.h"

#include <Wire.h>

#include "config.h"

namespace nfc {

namespace {

// Direcciones I2C (7 bits) del ST25DV: memoria de usuario y area de sistema
constexpr uint8_t USER = 0x53;
constexpr uint8_t SYST = 0x57;

bool present_ = false;
uint8_t ccLen_ = 4;  // el CC (Capability Container) ocupa 4 u 8 bytes al principio
String url_;
String bus_;
String diag_;
uint32_t lastTry_ = 0;

bool ack(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

bool readMem(uint8_t dev, uint16_t addr, uint8_t* buf, size_t len) {
  while (len) {
    size_t n = len < 32 ? len : 32;
    Wire.beginTransmission(dev);
    Wire.write((uint8_t)(addr >> 8));
    Wire.write((uint8_t)(addr & 0xFF));
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom(dev, (uint8_t)n) != n) return false;
    for (size_t i = 0; i < n; i++) buf[i] = Wire.read();
    addr += n;
    buf += n;
    len -= n;
  }
  return true;
}

// Escribe en bloques que no cruzan limites de 16 bytes y espera a que el chip
// termine cada uno (hasta entonces no contesta en el bus).
bool writeMem(uint16_t addr, const uint8_t* data, size_t len) {
  while (len) {
    size_t n = 16 - (addr % 16);
    if (n > len) n = len;
    Wire.beginTransmission(USER);
    Wire.write((uint8_t)(addr >> 8));
    Wire.write((uint8_t)(addr & 0xFF));
    Wire.write(data, n);
    if (Wire.endTransmission() != 0) return false;
    uint32_t t0 = millis();
    while (!ack(USER)) {
      if (millis() - t0 > 30) return false;
      delay(1);
    }
    addr += n;
    data += n;
    len -= n;
  }
  return true;
}

const char* PREFIX[] = {"", "http://www.", "https://www.", "http://", "https://"};

// Lee la URL guardada (registro NDEF de tipo URI dentro de un TLV 0x03)
String readStoredUrl() {
  uint8_t h[2];
  if (!readMem(USER, ccLen_, h, 2)) return String();
  if (h[0] != 0x03 || h[1] < 5 || h[1] >= 0xFF) return String();
  uint8_t rec[256];
  if (!readMem(USER, ccLen_ + 2, rec, h[1])) return String();
  if (rec[0] != 0xD1 || rec[1] != 0x01 || rec[3] != 'U' || rec[2] + 4 != h[1]) return String();
  if (rec[4] > 4) return String();
  String s = PREFIX[rec[4]];
  for (uint8_t i = 0; i < rec[2] - 1; i++) s += (char)rec[5 + i];
  return s;
}

}  // namespace

bool begin() {
  if (!cfg::NFC_ENABLED) return false;
  Wire.begin(cfg::PIN_NFC_SDA, cfg::PIN_NFC_SCL);
  Wire.setClock(100000);

  // Dispositivos en el bus: ayuda a ver si el cableado o la direccion fallan
  String found;
  for (uint8_t a = 0x08; a < 0x78; a++) {
    if (ack(a)) found += String(a < 16 ? " 0x0" : " 0x") + String(a, HEX);
  }
  found.trim();
  bus_ = found;
  Serial.printf("[nfc] I2C (SDA=GPIO%u, SCL=GPIO%u): %s\n", cfg::PIN_NFC_SDA, cfg::PIN_NFC_SCL,
                found.length() ? found.c_str() : "nada");

  present_ = ack(USER) && ack(SYST);
  if (!present_) {
    Serial.println("[nfc] ST25DV no detectado (0x53/0x57): revisa el cableado");
    return false;
  }

  uint8_t id[9];
  if (readMem(SYST, 0x0017, id, sizeof(id))) {
    Serial.printf("[nfc] ST25DV detectado, IC_REF 0x%02X, UID %02X%02X%02X%02X%02X%02X%02X%02X\n", id[0],
                  id[8], id[7], id[6], id[5], id[4], id[3], id[2], id[1]);
  }

  // El chip suele venir de fabrica con el CC puesto: lo respetamos
  uint8_t cc[8];
  if (!readMem(USER, 0, cc, sizeof(cc))) {
    Serial.println("[nfc] no se puede leer la memoria");
    present_ = false;
    return false;
  }
  Serial.printf("[nfc] CC: %02X %02X %02X %02X %02X %02X %02X %02X\n", cc[0], cc[1], cc[2], cc[3],
                cc[4], cc[5], cc[6], cc[7]);
  if (cc[0] == 0xE1) {
    ccLen_ = 4;
  } else if (cc[0] == 0xE2) {
    ccLen_ = 8;
  } else {
    // Sin CC: E1 = tag tipo 5 de 4 bytes, 40 = version 1.0 con lectura/escritura libre,
    // FF = 255 x 8 = 2040 bytes de NDEF, 00 = sin lectura de varios bloques (iPhone)
    const uint8_t def[4] = {0xE1, 0x40, 0xFF, 0x00};
    ccLen_ = 4;
    bool ok = writeMem(0, def, 4);
    if (ok) memcpy(cc, def, 4);
    Serial.printf("[nfc] el chip no tenia CC: lo escribo (%s)\n", ok ? "ok" : "ERROR");
  }
  // El iPhone ignora en segundo plano las etiquetas que anuncian lectura de
  // varios bloques (CC byte 3, bit 0): se quita ese bit y se deja el resto igual.
  if (cfg::NFC_IOS_COMPAT && (cc[0] == 0xE1 || cc[0] == 0xE2) && (cc[3] & 0x01)) {
    uint8_t b3 = cc[3] & ~0x01;
    bool ok = writeMem(3, &b3, 1);
    uint8_t back = 0;
    ok = ok && readMem(USER, 3, &back, 1) && back == b3;
    Serial.printf("[nfc] CC byte 3: %02X -> %02X para el iPhone (%s)\n", cc[3], b3, ok ? "ok" : "ERROR");
    if (ok) cc[3] = b3;
  }

  // Registros de radio (solo lectura): RF_MNGT estatico y dinamico (bit0 = radio
  // desactivada, bit1 = radio dormida), proteccion del area 1 y su tamano
  auto reg = [](uint8_t dev, uint16_t a) {
    uint8_t v;
    char b[8];
    if (!readMem(dev, a, &v, 1)) return String("??");
    snprintf(b, sizeof(b), "%02X", v);
    return String(b);
  };
  char ccs[20];
  snprintf(ccs, sizeof(ccs), "%02X%02X%02X%02X%02X%02X%02X%02X", cc[0], cc[1], cc[2], cc[3], cc[4], cc[5], cc[6], cc[7]);
  diag_ = String("cc=") + ccs + " rfMngt=" + reg(SYST, 0x0003) + " rfMngtDyn=" + reg(USER, 0x2003) +
          " rfa1ss=" + reg(SYST, 0x0004) + " enda1=" + reg(SYST, 0x0005);
  Serial.printf("[nfc] %s\n", diag_.c_str());

  url_ = readStoredUrl();
  Serial.printf("[nfc] URL en el chip: %s\n", url_.length() ? url_.c_str() : "(ninguna)");
  return true;
}

bool present() { return present_; }

const String& url() { return url_; }

const String& bus() { return bus_; }

const String& diag() { return diag_; }

void poll() {
  if (!cfg::NFC_ENABLED || present_ || millis() - lastTry_ < 15000) return;
  lastTry_ = millis();
  begin();
}

const char* state() { return !cfg::NFC_ENABLED ? "off" : present_ ? "ok" : "absent"; }

bool setUrl(const String& url) {
  if (!present_) return false;
  if (!url.length()) {
    // Mensaje vacio: TLV 0x03 de longitud 0 y fin de TLVs
    const uint8_t none[3] = {0x03, 0x00, 0xFE};
    if (!writeMem(ccLen_, none, sizeof(none))) {
      url_ = "?";
      Serial.println("[nfc] no se pudo vaciar, se reintenta");
      return false;
    }
    url_ = "";
    Serial.println("[nfc] sin mensaje (no transmite)");
    return true;
  }
  uint8_t code = 0;
  size_t skip = 0;
  if (url.startsWith("https://")) { code = 4; skip = 8; }
  else if (url.startsWith("http://")) { code = 3; skip = 7; }
  size_t rest = url.length() - skip;
  if (rest > 249) {
    Serial.println("[nfc] URL demasiado larga");
    return false;
  }

  uint8_t rec[256];
  size_t payload = 1 + rest;
  rec[0] = 0xD1;  // inicio y fin de mensaje, registro corto, tipo conocido
  rec[1] = 0x01;  // longitud del tipo
  rec[2] = payload;
  rec[3] = 'U';   // URI
  rec[4] = code;
  memcpy(rec + 5, url.c_str() + skip, rest);
  uint8_t msgLen = 4 + payload;
  rec[msgLen] = 0xFE;  // fin de los TLV

  // Un movil que lea a mitad de escritura no debe ver un mensaje a medias:
  // primero se deja el mensaje vacio, luego el cuerpo y por ultimo la longitud.
  const uint8_t empty[2] = {0x03, 0x00};
  bool ok = writeMem(ccLen_, empty, 2) && writeMem(ccLen_ + 2, rec, msgLen + 1) &&
            writeMem(ccLen_ + 1, &msgLen, 1);
  if (!ok) {
    url_ = "?";
    Serial.println("[nfc] no se pudo escribir (movil leyendo?), se reintenta");
    return false;
  }
  String back = readStoredUrl();
  if (back != url) {
    url_ = "?";
    Serial.printf("[nfc] la comprobacion no coincide (leido: %s)\n", back.c_str());
    return false;
  }
  url_ = url;
  Serial.printf("[nfc] URL escrita y verificada: %s\n", url.c_str());
  return true;
}

}  // namespace nfc
