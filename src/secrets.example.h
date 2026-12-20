// Copia este archivo como secrets.h y pon tus datos.
#pragma once
#define WIFI_SSID "TU_WIFI"
#define WIFI_PASS "TU_CLAVE"

// ---- Actualizacion por WiFi (OTA, opcional) ----
// La misma clave va en secrets.ini. Sin OTA_PASS no hay OTA.
// #define OTA_PASS "una_clave_larga"

// ---- Redes WiFi extra (opcional) ----
// El Dot se conecta a la red conocida con mejor senal. Solo 2,4 GHz.
// En iPhone, activa "Maximizar compatibilidad" en Compartir Internet.
// #define WIFI_EXTRA \
//   {"iPhone de JL", "clave_del_movil"}, \
//   {"WiFi_Oficina", "clave_oficina"},

// ---- MQTT (opcional: si no se define MQTT_HOST, solo se usa HTTP local) ----
// #define MQTT_HOST "xxxxxxxx.ala.eu-central-1.emqxsl.com"
// #define MQTT_PORT 8883
// #define MQTT_USER "dot01"
// #define MQTT_PASS "CLAVE_DEL_DOT"
// Certificado de la CA del broker (PEM), para verificar el servidor:
// static const char MQTT_CA_PEM[] = R"PEM(
// -----BEGIN CERTIFICATE-----
// ...
// -----END CERTIFICATE-----
// )PEM";
// #define MQTT_CA_CERT MQTT_CA_PEM
