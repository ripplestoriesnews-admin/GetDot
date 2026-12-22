#include "display/Icons.h"

#include "display/Display.h"

namespace icons {

using gfx::BLACK;
using gfx::WHITE;

int wifiLevel(int rssi) {
  if (rssi >= -60) return 4;
  if (rssi >= -70) return 3;
  if (rssi >= -80) return 2;
  if (rssi >= -90) return 1;
  return 0;
}

int16_t wifiWidth(uint8_t s) { return 16 * s + 1; }

void wifi(int16_t x, int16_t y, int rssi, bool connected, uint8_t s) {
  Adafruit_GFX& d = gfx::canvas();
  int level = connected ? wifiLevel(rssi) : 0;
  int16_t w = wifiWidth(s), h = 12 * s;
  // Centro de los arcos: abajo en el centro, subido para que quepa el punto
  float cx = x + (w - 1) / 2.0f, cy = y + h - 1 - 1.6f * s;
  // Radios (en unidades de s) del punto y de los tres arcos
  const float dotR = 1.7f;
  const float arcIn[3] = {3.4f, 6.2f, 9.0f};
  const float arcOut[3] = {5.0f, 7.8f, 10.6f};
  for (int16_t py = y; py < y + h; py++) {
    for (int16_t px = x; px < x + w; px++) {
      float dx = px - cx, dy = cy - py;
      float r = sqrtf(dx * dx + dy * dy) / s;
      int part = -1;  // 0 = punto, 1..3 = arcos
      if (r <= dotR) part = 0;
      else if (dy > 0 && fabsf(dx) <= dy) {  // abanico de 90 grados hacia arriba
        for (int i = 0; i < 3; i++) {
          if (r >= arcIn[i] && r <= arcOut[i]) part = i + 1;
        }
      }
      if (part < 0) continue;
      bool on = part < level;
      if (on || ((px + py) & 1) == 0) d.drawPixel(px, py, BLACK);
    }
  }
  if (!connected) {
    uint8_t t = s > 1 ? s : 1;
    int16_t m = 2 * s;  // aspa algo mas pequena que el icono
    int16_t x0 = x + m, y0 = y + m, x1 = x + w - 1 - m, y1 = y + h - 1;
    // Con borde blanco para que se lea sobre los arcos
    gfx::thickLine(x0, y0, x1, y1, t + 2, WHITE);
    gfx::thickLine(x0, y1, x1, y0, t + 2, WHITE);
    gfx::thickLine(x0, y0, x1, y1, t, BLACK);
    gfx::thickLine(x0, y1, x1, y0, t, BLACK);
  }
}

void battery(int16_t x, int16_t y, int pct) {
  if (pct < 0) return;
  Adafruit_GFX& d = gfx::canvas();
  d.drawRect(x, y, 20, 11, BLACK);
  d.fillRect(x + 20, y + 3, 2, 5, BLACK);
  int16_t w = (int16_t)(16L * constrain(pct, 0, 100) / 100);
  if (w > 0) d.fillRect(x + 2, y + 2, w, 7, BLACK);
}

void check(int16_t cx, int16_t cy, int16_t r) {
  Adafruit_GFX& d = gfx::canvas();
  d.fillCircle(cx, cy, r, BLACK);
  uint8_t t = r / 6 > 2 ? r / 6 : 2;
  int16_t ax = cx - r * 5 / 10, ay = cy + r / 20;
  int16_t bx = cx - r * 15 / 100, by = cy + r * 4 / 10;
  int16_t ex = cx + r * 5 / 10, ey = cy - r * 4 / 10;
  gfx::thickLine(ax, ay, bx, by, t, WHITE);
  gfx::thickLine(bx, by, ex, ey, t, WHITE);
}

void bell(int16_t cx, int16_t y, int16_t s) {
  Adafruit_GFX& d = gfx::canvas();
  int16_t r = s * 30 / 100;           // radio de la cupula
  int16_t domeY = y + s * 8 / 100 + r;
  int16_t bodyBottom = y + s * 78 / 100;
  // Asa
  d.fillCircle(cx, y + s * 6 / 100, s * 6 / 100 + 1, BLACK);
  // Cupula y cuerpo
  d.fillCircle(cx, domeY, r, BLACK);
  d.fillRect(cx - r, domeY, 2 * r + 1, bodyBottom - domeY, BLACK);
  // Faldon
  int16_t flare = s * 16 / 100;
  d.fillTriangle(cx - r, domeY + r / 2, cx - r - flare, bodyBottom, cx - r,
                 bodyBottom, BLACK);
  d.fillTriangle(cx + r, domeY + r / 2, cx + r + flare, bodyBottom, cx + r,
                 bodyBottom, BLACK);
  d.fillRect(cx - r - flare, bodyBottom, 2 * (r + flare) + 1, s * 7 / 100 + 1,
             BLACK);
  // Badajo
  d.fillCircle(cx, y + s * 92 / 100, s * 8 / 100 + 1, BLACK);
}

}  // namespace icons
