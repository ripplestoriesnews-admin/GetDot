// Configuracion del DOT: pines, identidad, tiempos y opciones.
#pragma once
#include <Arduino.h>

#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "Falta src/secrets.h: copia src/secrets.example.h como src/secrets.h y pon tu WiFi"
#endif

namespace cfg {

// ---- Identidad ----
constexpr const char* DOT_ID        = "dot01";
constexpr const char* HOSTNAME      = "dot";      // http://dot.local
constexpr const char* DEFAULT_TABLE = "1";

// ---- Pantalla Waveshare 2.7" V2 (GxEPD2_270_GDEY027T91) ----
constexpr uint8_t PIN_EPD_CS   = 5;   // D1
constexpr uint8_t PIN_EPD_DC   = 12;  // D6
constexpr uint8_t PIN_EPD_RST  = 16;  // D0
constexpr uint8_t PIN_EPD_BUSY = 4;   // D2
constexpr uint8_t EPD_ROTATION = 3;   // horizontal 264 x 176, girada 180 grados (1 = sin girar)

// Fuentes Santander (src/assets/fonts, generadas con tools/fontconv.py; fuera de git).
// false = todo con Helvetica U8g2. Si faltan los archivos, tambien Helvetica.
constexpr bool CORPORATE_FONTS = true;

// Refresco parcial (~0,5 s, sin parpadeo) para los cambios durante el cobro.
// Reposo y Sin conexion siempre con refresco completo (~2 s) para limpiar
// restos de la imagen anterior; tambien tras MAX_PARTIALS parciales seguidos.
constexpr bool    PARTIAL_REFRESH = true;
constexpr uint8_t MAX_PARTIALS    = 5;

// ---- NFC (Adafruit ST25DV16K por I2C) ----
// Usa GPIO0 (SCL) y GPIO2 (SDA): son D3 y D4, los de KEY1 y KEY2, que dejan de
// ser botones mientras el NFC este activo. Sin el chip conectado no pasa nada.
constexpr bool    NFC_ENABLED = true;
// iPhone: solo lee la etiqueta sin app (en segundo plano) si la cabecera del chip
// (CC, byte 3) NO anuncia lectura de varios bloques (bit 0). Al arrancar se quita
// ese bit si esta puesto. false = dejar el CC como venga.
constexpr bool    NFC_IOS_COMPAT = true;
constexpr uint8_t PIN_NFC_SCL = 0;  // D3
constexpr uint8_t PIN_NFC_SDA = 2;  // D4

// ---- Tira de LEDs WS2812B ----
// Pin de datos D8 (GPIO15); 5V y GND de la tira a VIN/GND (o fuente de 5 V aparte).
constexpr bool     LEDS_ENABLED = true;
constexpr uint8_t  PIN_LEDS = 15;            // D8
constexpr uint8_t  LED_COUNT = 5;
constexpr uint8_t  LED_MAX_BRIGHTNESS = 120;  // 0-255: limita el brillo y el consumo (5 LEDs a tope = 300 mA)
constexpr uint32_t LED_PERIOD_SLOW_MS = 3000;       // pulso "lento": camarero y cobro
constexpr uint32_t LED_PERIOD_VERY_SLOW_MS = 6000;  // pulso "muy lento": carta

// ---- Botones (cierran contra GND) ----
// KEY1=D3, KEY2=D4, KEY3=SD3, KEY4=RX. Con NFC, KEY1 y KEY2 no existen.
constexpr uint8_t NO_PIN = 0xFF;
constexpr uint8_t BTN_COUNT = 4;
constexpr uint8_t BTN_PINS[BTN_COUNT] = {NFC_ENABLED ? NO_PIN : 0, NFC_ENABLED ? NO_PIN : 2, 10, 3};
// Boton principal (KEY3): en reposo muestra la carta; en el resto, llama al camarero
constexpr uint8_t KEY_MAIN = 3;
constexpr uint8_t KEY_SLEEP  = NFC_ENABLED ? 4 : 1;  // pulsacion larga (fase 6, aun sin hacer)

constexpr uint32_t BTN_DEBOUNCE_MS    = 50;
constexpr uint32_t BTN_LONG_MS        = 1500;
constexpr uint32_t BTN_BOOT_IGNORE_MS = 1500;  // ignora botones al arrancar

// Cuenta dividida: casillas como mucho (las que caben en la columna izquierda)
constexpr uint8_t MAX_SHARES = 10;

// ---- Tiempos ----
constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 15000;
constexpr uint32_t OFFLINE_GRACE_MS        = 8000;   // cortes breves no cambian la pantalla
constexpr uint32_t PAID_SCREEN_MS          = 10000;  // PAID -> FEEDBACK (o IDLE)
constexpr uint32_t FEEDBACK_SCREEN_MS      = 5UL * 60 * 1000;  // QR de valoracion -> IDLE
constexpr uint32_t WAITER_SCREEN_MS        = 8000;   // WAITER -> estado anterior
constexpr uint32_t WAITER_CALL_MAX_MS      = 10UL * 60 * 1000;  // llamada sin atender caduca
constexpr uint32_t MENU_SCREEN_MS          = 15UL * 60 * 1000;  // MENU -> IDLE
constexpr uint32_t BILL_SCREEN_MS          = 60000;  // "Conta solicitada" hasta que llegue el cobro
constexpr uint32_t STATUS_EVERY_MS         = 30000;
// Indicador de WiFi: muestra del RSSI cada WIFI_SAMPLE_MS (media movil); se
// redibuja cuando el nivel cambia y se mantiene WIFI_STABLE_SAMPLES muestras,
// y como mucho una vez cada WIFI_REDRAW_MIN_MS.
constexpr uint32_t WIFI_SAMPLE_MS          = 5000;
constexpr uint8_t  WIFI_STABLE_SAMPLES     = 3;
constexpr uint32_t WIFI_REDRAW_MIN_MS      = 30000;

// ---- Energia ----
// En reposo el WiFi pasa a light sleep (despierta en cada beacon del router) y
// el bucle hace una pausa corta para que la CPU tambien duerma. Fuera de reposo,
// WiFi siempre despierto para que los mensajes lleguen sin retraso.
constexpr bool IDLE_LIGHT_SLEEP = true;
constexpr uint32_t IDLE_LOOP_PAUSE_MS = 30;  // corta: el boton se sigue leyendo bien
// Bateria 18650 medida en A0 con un divisor de dos 10k: B+ -- 10k -- A0 -- 10k -- GND.
// La NodeMCU ya trae otro divisor 220k/100k en A0 (fondo de escala 3,2 V en el pin),
// que queda en paralelo con el 10k de abajo:
//   V = lectura/1023 * 3,2 * (10 + 10||320)/(10||320) = lectura/1023 * 6,50
// Si se cambian las resistencias o tras calibrar con polimetro, ajustar BATT_SCALE.
constexpr bool HAS_BATTERY = true;
constexpr float BATT_SCALE = 6.50f;          // voltios de bateria a lectura 1023
constexpr uint32_t BATT_SAMPLE_MS = 20000;   // cada cuanto se mide
constexpr float BATT_EMPTY_V = 3.30f;        // 0 %
constexpr uint8_t BATT_STABLE_SAMPLES = 3;   // muestras seguidas antes de redibujar
constexpr float BATT_CHARGE_JUMP_V = 0.06f;  // salto que indica enchufar o desenchufar

// ---- Pruebas ----
// true = IP en pequeno bajo la marca (para encontrar la pagina de pruebas local;
// tambien sirve http://dot.local)
constexpr bool SHOW_IP_ON_IDLE = false;

}  // namespace cfg
