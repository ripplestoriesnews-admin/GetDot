#include "display/Icons.h"

#include "display/Display.h"

namespace icons {

using gfx::BLACK;
using gfx::WHITE;

static int wifiLevel(int rssi) {
  if (rssi >= -55) return 4;
  if (rssi >= -65) return 3;
  if (rssi >= -75) return 2;
  if (rssi >= -85) return 1;
  return 0;
}

int16_t wifiWidth(uint8_t s) { return 4 * 3 * s + 3 * s; }

void wifi(int16_t x, int16_t y, int rssi, bool connected, uint8_t s) {
  Adafruit_GFX& d = gfx::canvas();
  int level = connected ? wifiLevel(rssi) : 0;
  int16_t bw = 3 * s, gap = s, hMax = 12 * s;
  for (int i = 0; i < 4; i++) {
    int16_t bh = 3 * s * (i + 1);
    int16_t bx = x + i * (bw + gap);
    int16_t by = y + hMax - bh;
    if (i < level) d.fillRect(bx, by, bw, bh, BLACK);
    else d.drawRect(bx, by, bw, bh, BLACK);
  }
  if (!connected) {
    int16_t w = wifiWidth(s);
    uint8_t t = s > 1 ? s : 1;
    // Aspa con borde blanco para que se lea sobre las barras
    gfx::thickLine(x, y, x + w - 1, y + hMax - 1, t + 2, WHITE);
    gfx::thickLine(x, y + hMax - 1, x + w - 1, y, t + 2, WHITE);
    gfx::thickLine(x, y, x + w - 1, y + hMax - 1, t, BLACK);
    gfx::thickLine(x, y + hMax - 1, x + w - 1, y, t, BLACK);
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
