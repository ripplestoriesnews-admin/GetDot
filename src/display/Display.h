// Capa de dibujo: driver e-paper, texto con fuentes U8g2 (con simbolo del euro),
// QR generado en la placa y utilidades de maquetacion.
#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <GxEPD2.h>

namespace gfx {

constexpr uint16_t BLACK = GxEPD_BLACK;
constexpr uint16_t WHITE = GxEPD_WHITE;

enum class Font : uint8_t {
  Small,      // helvR08
  SmallBold,  // helvB08
  Body,       // helvR10
  BodyBold,   // helvB10
  H3,         // helvB12
  H2,         // helvB14
  H1,         // helvB18
  Huge,       // helvB24
};

enum class Align : uint8_t { Left, Center, Right };

void begin();
int16_t width();
int16_t height();
Adafruit_GFX& canvas();

void clear();   // fondo blanco
// Envia el dibujo al panel y lo deja en hibernacion.
// partial = refresco parcial (~0,5 s, sin parpadeo pero con algo de fantasma).
void flush(bool partial = false);

int16_t ascent(Font f);
int16_t textWidth(Font f, const String& s);
// Dibuja texto en la linea base indicada. Admite UTF-8 y el simbolo €.
void text(Font f, int16_t x, int16_t baseline, const String& s,
          Align a = Align::Left, uint16_t color = BLACK);
// La fuente mas grande de la lista en la que cabe el texto (o la ultima).
Font fit(const String& s, int16_t maxW, const Font* fonts, size_t n);
// Recorta con "..." si no cabe.
String ellipsize(Font f, const String& s, int16_t maxW);

void hline(int16_t x, int16_t y, int16_t w, uint16_t color = BLACK);
void thickLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t t,
               uint16_t color = BLACK);

// QR centrado en el rectangulo, con modulos de tamano entero (version 1-10).
// Devuelve el tamano en pixeles dibujado, o 0 si no cabe.
int16_t qr(int16_t x, int16_t y, int16_t w, int16_t h, const String& data);
// Lo ultimo dibujado, en la orientacion nativa del panel (1 bit, 1 = blanco).
// Rotacion de pantalla: cfg::EPD_ROTATION
const uint8_t* frameBuffer(uint16_t& w, uint16_t& h, size_t& len);

}  // namespace gfx
