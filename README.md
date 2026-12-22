# DOT - firmware (fase 1)

NodeMCU ESP8266 + Waveshare 2.7" e-Paper HAT V2.
El DOT muestra estados (reposo, cobro, pago parcial, pagado, camarero avisado,
sin conexion) a partir de mensajes JSON y avisa cuando se pulsa el boton del camarero.

## Primera vez
1. Copia `src/secrets.example.h` como `src/secrets.h` y pon tu WiFi (no se sube a git).
2. VS Code -> PlatformIO: (check) Compilar, (->) Subir, (enchufe) Monitor serie.
   Cierra el monitor serie antes de subir: si no, el puerto da "Acceso denegado".

## Probar
Abre en el movil o el PC, en la misma red WiFi, la IP que sale en la pantalla
(o http://dot.local). La pagina de pruebas hace de app TPV y de pagina de pago:
enviar cobro, registrar pagos, simular el boton del camarero, flujo completo y JSON manual.

## MQTT (fase 3)
Si `secrets.h` define `MQTT_HOST`, el DOT se conecta al broker (EMQX Cloud
Serverless, TLS en el 8883, verificando la CA de `emqxsl-ca.crt`) y la pagina
de pruebas HTTP sigue funcionando a la vez. Topicos:
- `dot/dot01/cmd`: comandos hacia el DOT (los mismos JSON que en `/cmd`)
- `dot/dot01/evt`: `waiter_call`, `button`, `error`
- `dot/dot01/status`: ultimo estado (retenido)
- `dot/dot01/online`: `1` / `0` (retenido; el `0` lo pone el broker si el DOT se cae)

Las web apps se conectan por websockets con TLS (puerto 8084) con el usuario `webapp`.

## Estructura
```
src/
  main.cpp        solo conecta los modulos
  config.h        pines, id del DOT, tiempos, opciones
  secrets.h       WiFi (local, ignorado por git)
  display/        driver e-paper, texto U8g2 con €, QR, iconos
  screens/        una funcion por estado; solo dibujan el Model
  state/          maquina de estados: transiciones y timeouts
  input/          botones: antirrebote, pulsacion corta y larga
  protocol/       JSON hacia y desde el DOT (ver Protocol.h)
  transport/      interfaz Transport + HttpLocalTransport, WiFi/mDNS, pagina de pruebas
  power/          esqueleto de energia (fase 6)
  assets/         logo provisional
legacy/           firmware anterior (envio de imagenes), solo como referencia
```

## Fuentes corporativas
Las fuentes Santander no estan en el repositorio (licencia). Sin ellas el firmware
compila igual y usa Helvetica. Para usarlas, con los `.otf` en `assets_src/fonts/`:
genera `src/assets/fonts/` con `tools/fontconv.py`. La web las lleva en `web/fonts/`
(tambien fuera de git) y se publica con `vercel --prod` desde `web/`.

## Conexiones
Pantalla: VCC=3V3, GND=GND, DIN=D7, CLK=D5, CS=D1, DC=D6, RST=D0, BUSY=D2
Botones: KEY1(pin29)->D3, KEY2(pin31)->D4, KEY3(pin33)->SD3, KEY4(pin35)->RX
Boton del camarero: KEY3 (`cfg::KEY_WAITER`). KEY1 y KEY2 no deben estar pulsados al encender.
