#include "display/Display.h"

// GxEPD2 no expone su buffer; lo abrimos solo en este archivo para /screen
// (misma disposicion en memoria, solo cambia la visibilidad)
#define private public
#include <GxEPD2_BW.h>
#undef private
#include <U8g2_for_Adafruit_GFX.h>
#include <qrcode.h>

#include "config.h"

// Las fuentes corporativas (src/assets/fonts) no estan en el repositorio publico:
// se generan en local con tools/fontconv.py. Sin ellas, todo sale en Helvetica.
#if __has_include("assets/fonts/SanHead_Bold_12.h")
#define DOT_CORPORATE_FONTS 1
#include "assets/fonts/SanHead_Bold_12.h"
#include "assets/fonts/SanHead_Bold_14.h"
#include "assets/fonts/SanHead_Bold_19.h"
#include "assets/fonts/SanHead_Bold_25.h"
#include "assets/fonts/SanMicro_Bold_11.h"
#include "assets/fonts/SanMicro_Reg_11.h"
#define CORP(font, cap) &font, cap
#else
#define DOT_CORPORATE_FONTS 0
#define CORP(font, cap) nullptr, 0
#endif

namespace gfx {

namespace {

GxEPD2_BW<GxEPD2_270_GDEY027T91, GxEPD2_270_GDEY027T91::HEIGHT> epd(
    GxEPD2_270_GDEY027T91(cfg::PIN_EPD_CS, cfg::PIN_EPD_DC, cfg::PIN_EPD_RST,
                          cfg::PIN_EPD_BUSY));
U8G2_FOR_ADAFRUIT_GFX u8;

const char EURO[] = "\xE2\x82\xAC";  // € en UTF-8
constexpr size_t EURO_LEN = 3;
constexpr uint8_t GFX_EURO = 0x80;   // codigo del € en las fuentes de tools/fontconv.py

// Cada tamano usa una fuente corporativa (Adafruit GFX, generada con
// tools/fontconv.py) o una Helvetica U8g2. A 8 px se queda la Helvetica:
// con la corporativa se pierden las tildes.
struct FontDef {
  const uint8_t* u8;   // Helvetica U8g2 (siempre, como alternativa)
  const GFXfont* gfx;  // corporativa, o nullptr
  int8_t cap;          // altura de mayuscula de la corporativa
};

FontDef fontDef(Font f) {
  switch (f) {
    case Font::Small:     return {u8g2_font_helvR08_tf, nullptr, 0};
    case Font::SmallBold: return {u8g2_font_helvB08_tf, nullptr, 0};
    case Font::Body:      return {u8g2_font_helvR10_tf, CORP(SanMicro_Reg_11, SANMICRO_REG_11_CAP)};
    case Font::BodyBold:  return {u8g2_font_helvB10_tf, CORP(SanMicro_Bold_11, SANMICRO_BOLD_11_CAP)};
    case Font::H3:        return {u8g2_font_helvB12_tf, CORP(SanHead_Bold_12, SANHEAD_BOLD_12_CAP)};
    case Font::H2:        return {u8g2_font_helvB14_tf, CORP(SanHead_Bold_14, SANHEAD_BOLD_14_CAP)};
    case Font::H1:        return {u8g2_font_helvB18_tf, CORP(SanHead_Bold_19, SANHEAD_BOLD_19_CAP)};
    case Font::Huge:      return {u8g2_font_helvB24_tf, CORP(SanHead_Bold_25, SANHEAD_BOLD_25_CAP)};
  }
  return {u8g2_font_helvR10_tf, nullptr, 0};
}

const GFXfont* corporate(Font f) {
  return cfg::CORPORATE_FONTS && DOT_CORPORATE_FONTS ? fontDef(f).gfx : nullptr;
}

const uint8_t* fontData(Font f) { return fontDef(f).u8; }

// ---- Fuentes GFX: UTF-8 -> codigos 0x20-0xFF (+ € en 0x80) ----

// Lee el siguiente caracter UTF-8 y lo traduce al codigo de la fuente.
uint8_t nextCode(const String& s, unsigned& i) {
  uint8_t c = s[i++];
  if (c < 0x80) return c;
  uint32_t cp;
  int extra;
  if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; extra = 1; }
  else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; extra = 2; }
  else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; extra = 3; }
  else return '?';
  while (extra-- > 0 && i < s.length()) cp = (cp << 6) | (s[i++] & 0x3F);
  if (cp == 0x20AC) return GFX_EURO;
  if (cp >= 0xA0 && cp <= 0xFF) return (uint8_t)cp;
  return '?';
}

GFXglyph glyphOf(const GFXfont* f, uint8_t code) {
  GFXglyph g;
  GFXfont font;
  memcpy_P(&font, f, sizeof(font));
  if (code < font.first || code > font.last) code = '?';
  memcpy_P(&g, &font.glyph[code - font.first], sizeof(g));
  return g;
}

int16_t gfxWidth(const GFXfont* f, const String& s) {
  int16_t w = 0;
  for (unsigned i = 0; i < s.length();) w += glyphOf(f, nextCode(s, i)).xAdvance;
  return w;
}

void gfxDraw(const GFXfont* f, int16_t x, int16_t baseline, const String& s, uint16_t color) {
  epd.setFont(f);
  epd.setTextColor(color);
  epd.setTextSize(1);
  epd.setCursor(x, baseline);
  for (unsigned i = 0; i < s.length();) {
    uint8_t code = nextCode(s, i);
    if (code == '\n' || code == '\r') continue;
    epd.write(code);
  }
  epd.setFont(nullptr);
}

// Las fuentes U8g2 _tf solo llegan a Latin-1, asi que el € se dibuja a mano
// con primitivas, a la altura de las mayusculas de la fuente.
struct EuroGeom {
  int16_t r, t;
};

EuroGeom euroGeom(int16_t asc) {
  EuroGeom g;
  g.r = asc / 2;
  if (g.r < 3) g.r = 3;
  g.t = (asc + 3) / 7;
  if (g.t < 1) g.t = 1;
  return g;
}

int16_t euroWidth(int16_t asc) {
  EuroGeom g = euroGeom(asc);
  return 2 * g.r + g.t + 2;
}

void drawEuro(int16_t x, int16_t base, int16_t asc, uint16_t fg) {
  uint16_t bg = (fg == BLACK) ? WHITE : BLACK;
  EuroGeom g = euroGeom(asc);
  int16_t cx = x + g.r + g.t;
  int16_t cy = base - g.r;
  // Anillo
  epd.fillCircle(cx, cy, g.r, fg);
  epd.fillCircle(cx, cy, g.r - g.t, bg);
  // Abre el lado derecho para formar la C
  int16_t gap = g.r * 6 / 10;
  epd.fillRect(cx + g.r / 4, cy - gap, g.r - g.r / 4 + 1, 2 * gap + 1, bg);
  // Dos barras horizontales
  int16_t s = g.r / 2;
  if (s < g.t + 1) s = g.t + 1;
  int16_t bx = cx - g.r - g.t;
  int16_t bw = (cx + g.r / 3) - bx;
  epd.fillRect(bx, cy - s / 2 - g.t / 2 - 1, bw, g.t, fg);
  epd.fillRect(bx, cy + s / 2 - g.t / 2 + 1, bw, g.t, fg);
}

void useFont(Font f, uint16_t color) {
  u8.setFont(fontData(f));
  u8.setFontMode(1);
  u8.setForegroundColor(color);
  u8.setBackgroundColor(color == BLACK ? WHITE : BLACK);
}

}  // namespace

void begin() {
  // 0 = sin diagnostico: con un valor, GxEPD2 vuelve a llamar a Serial.begin()
  // con RX activo y el pin RX deja de funcionar como boton (KEY4)
  epd.init(0);
  epd.setRotation(cfg::EPD_ROTATION);
  epd.setTextWrap(false);
  u8.begin(epd);
}

int16_t width() { return epd.width(); }
int16_t height() { return epd.height(); }
Adafruit_GFX& canvas() { return epd; }

void clear() {
  epd.setFullWindow();
  epd.fillScreen(WHITE);
}

void flush(bool partial) {
  // El parcial funciona tras hibernate(): el controlador conserva su RAM con la
  // imagen anterior, y GxEPD2 hace siempre completo el primer refresco tras init.
  epd.display(partial);
  epd.hibernate();
}

int16_t ascent(Font f) {
  if (corporate(f)) return fontDef(f).cap;
  u8.setFont(fontData(f));
  return u8.getFontAscent();
}

int16_t textWidth(Font f, const String& s) {
  if (const GFXfont* g = corporate(f)) return gfxWidth(g, s);
  u8.setFont(fontData(f));
  int16_t asc = u8.getFontAscent();
  int16_t w = 0;
  int pos = 0;
  while (true) {
    int i = s.indexOf(EURO, pos);
    String seg = s.substring(pos, i < 0 ? s.length() : i);
    w += u8.getUTF8Width(seg.c_str());
    if (i < 0) break;
    w += euroWidth(asc);
    pos = i + EURO_LEN;
  }
  return w;
}

void text(Font f, int16_t x, int16_t baseline, const String& s, Align a,
          uint16_t color) {
  if (a != Align::Left) {
    int16_t w = textWidth(f, s);
    x -= (a == Align::Center) ? w / 2 : w;
  }
  if (const GFXfont* g = corporate(f)) {
    gfxDraw(g, x, baseline, s, color);
    return;
  }
  useFont(f, color);
  int16_t asc = u8.getFontAscent();
  int pos = 0;
  while (true) {
    int i = s.indexOf(EURO, pos);
    String seg = s.substring(pos, i < 0 ? s.length() : i);
    if (seg.length()) x += u8.drawUTF8(x, baseline, seg.c_str());
    if (i < 0) break;
    drawEuro(x, baseline, asc, color);
    x += euroWidth(asc);
    pos = i + EURO_LEN;
  }
}

Font fit(const String& s, int16_t maxW, const Font* fonts, size_t n) {
  for (size_t i = 0; i < n; i++) {
    if (textWidth(fonts[i], s) <= maxW) return fonts[i];
  }
  return fonts[n - 1];
}

String ellipsize(Font f, const String& s, int16_t maxW) {
  if (textWidth(f, s) <= maxW) return s;
  String out = s;
  while (out.length() > 0) {
    // Quita un caracter UTF-8 completo del final
    int end = out.length() - 1;
    while (end > 0 && (out[end] & 0xC0) == 0x80) end--;
    out.remove(end);
    if (textWidth(f, out + "...") <= maxW) break;
  }
  return out + "...";
}

void hline(int16_t x, int16_t y, int16_t w, uint16_t color) {
  epd.drawFastHLine(x, y, w, color);
}

void thickLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t t,
               uint16_t color) {
  int16_t h = t / 2;
  for (int16_t dx = -h; dx < t - h; dx++) {
    for (int16_t dy = -h; dy < t - h; dy++) {
      epd.drawLine(x0 + dx, y0 + dy, x1 + dx, y1 + dy, color);
    }
  }
}

const uint8_t* frameBuffer(uint16_t& w, uint16_t& h, size_t& len) {
  w = GxEPD2_270_GDEY027T91::WIDTH;
  h = GxEPD2_270_GDEY027T91::HEIGHT;
  len = sizeof(epd._buffer);
  return epd._buffer;
}

int16_t qr(int16_t x, int16_t y, int16_t w, int16_t h, const String& data) {
  constexpr uint8_t MAX_VERSION = 10;
  static uint8_t buf[((4 * MAX_VERSION + 17) * (4 * MAX_VERSION + 17) + 7) / 8];
  // La libreria no comprueba si el texto cabe (devuelve OK y dibuja un QR roto),
  // asi que elegimos la version con la capacidad en bytes de ECC_LOW (versiones 1-10)
  static const uint16_t CAPACITY[MAX_VERSION] = {17, 32, 53, 78, 106, 134, 154, 192, 230, 271};
  uint8_t v = 1;
  while (v <= MAX_VERSION && data.length() > CAPACITY[v - 1]) v++;
  if (v > MAX_VERSION) return 0;
  QRCode code;
  if (qrcode_initText(&code, buf, v, ECC_LOW, data.c_str()) != 0) return 0;
  // Margen blanco de 2 modulos por lado si cabe (si no, 1; el resto lo da el fondo)
  int16_t side = min(w, h);
  int16_t scale = side / (code.size + 4);
  if (scale < 2) scale = side / (code.size + 2);
  if (scale < 1) return 0;
  int16_t px = code.size * scale;
  int16_t ox = x + (w - px) / 2;
  int16_t oy = y + (h - px) / 2;
  for (uint8_t my = 0; my < code.size; my++) {
    for (uint8_t mx = 0; mx < code.size; mx++) {
      if (qrcode_getModule(&code, mx, my)) {
        epd.fillRect(ox + mx * scale, oy + my * scale, scale, scale, BLACK);
      }
    }
  }
  return px;
}

}  // namespace gfx
