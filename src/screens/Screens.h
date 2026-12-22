// Una funcion por estado. Solo dibujan a partir del Model; no deciden nada.
#pragma once
#include "state/StateMachine.h"

namespace screens {

// Dibuja la pantalla del estado actual y refresca. netOnly = solo ha cambiado
// el indicador de red: refresco parcial si se puede (sin parpadeo).
void render(const Model& m, bool netOnly = false);
// El estado muestra la cabecera con el indicador de WiFi
bool hasHeader(State s);

void idle(const Model& m);
void menu(const Model& m);
void charge(const Model& m);
void partial(const Model& m);
void split(const Model& m);  // CHARGE/PARTIAL con la cuenta dividida
void paid(const Model& m);
void waiter(const Model& m);
void offline(const Model& m);
void feedback(const Model& m);  // QR de valoracion tras el pago
// Aviso de actualizacion por WiFi (se dibuja fuera de la maquina de estados)
void updating();

// Importe con la moneda de Texts.h, p. ej. "R$ 1.234,50"
String money(int32_t cents);

}  // namespace screens
