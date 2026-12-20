// NFC dinamico: chip ST25DV (Adafruit ST25DV16K) por I2C. El DOT escribe en el
// la misma URL que muestra en el QR, y el movil la lee acercandolo (sin app).
// El chip se alimenta del campo del movil al leer: el DOT no hace nada entonces.
#pragma once
#include <Arduino.h>

namespace nfc {

// Detecta el chip y lee lo que tiene guardado. Devuelve si hay chip.
bool begin();
bool present();
// Con URL vacia deja el chip sin mensaje (el movil no lee nada).
// Escribe un registro NDEF de tipo URI y lo comprueba leyendolo. Devuelve true
// si el chip queda con esa URL. Falla si un movil esta leyendo en ese instante:
// se puede reintentar un momento despues.
bool setUrl(const String& url);
// Lo que hay ahora mismo en el chip (vacio = sin mensaje; "?" = no se sabe, tras un fallo)
const String& url();
// "off" (desactivado en config.h), "absent" (no se detecta) o "ok"
const char* state();
// Direcciones I2C que contestan en el bus (diagnostico del cableado), p. ej. "0x53 0x57"
const String& bus();
// Registros de radio del chip, solo lectura (diagnostico)
const String& diag();
// Si no hay chip, vuelve a buscarlo cada pocos segundos (se puede conectar con el DOT encendido)
void poll();

}  // namespace nfc
