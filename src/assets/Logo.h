// Marca: logo de Getnet + "Dot".
// Bitmaps de 1 bit generados con tools/logoconv.py (assets_src/logos/Getnet.png)
// y tools/wordconv.py ("Dot" en Santander Headline Bold, a la altura de la G).
#pragma once
#include <Arduino.h>

#include "assets/logos/dot_word.h"
#include "assets/logos/getnet_160.h"
#include "assets/logos/getnet_200.h"
#include "display/Display.h"

namespace assets {

// Solo el logo de Getnet, centrado en cx, con su borde superior en top.
inline void drawLogo(int16_t cx, int16_t top) {
  Adafruit_GFX& d = gfx::canvas();
  if (d.width() >= 240) {
    d.drawBitmap(cx - GETNET_200_W / 2, top, getnet_200, GETNET_200_W, GETNET_200_H, gfx::BLACK);
  } else {
    d.drawBitmap(cx - GETNET_160_W / 2, top, getnet_160, GETNET_160_W, GETNET_160_H, gfx::BLACK);
  }
}

// "Getnet Dot" en una linea, centrado en (cx, cy). La D tiene la misma altura
// que la G y ambas apoyan en la misma linea base.
constexpr int16_t BRAND_GAP = 12;
constexpr int16_t BRAND_W = GETNET_160_W + BRAND_GAP + DOT_WORD_W;
constexpr int16_t BRAND_H = GETNET_160_H;

inline void drawBrand(int16_t cx, int16_t cy) {
  Adafruit_GFX& d = gfx::canvas();
  int16_t x = cx - BRAND_W / 2;
  int16_t top = cy - BRAND_H / 2;
  d.drawBitmap(x, top, getnet_160, GETNET_160_W, GETNET_160_H, gfx::BLACK);
  // La ultima fila del logo (pie de la n y la t) coincide con la base de "Dot"
  int16_t baseline = top + GETNET_160_H - 1;
  d.drawBitmap(x + GETNET_160_W + BRAND_GAP, baseline - (DOT_WORD_BASE - 1), dot_word,
               DOT_WORD_W, DOT_WORD_H, gfx::BLACK);
}

}  // namespace assets
