// Una funcion por estado. Solo dibujan a partir del Model; no deciden nada.
#pragma once
#include "state/StateMachine.h"

namespace screens {

void render(const Model& m);  // dibuja la pantalla del estado actual y refresca

void idle(const Model& m);
void menu(const Model& m);
void charge(const Model& m);
void partial(const Model& m);
void paid(const Model& m);
void waiter(const Model& m);
void offline(const Model& m);
// Aviso de actualizacion por WiFi (se dibuja fuera de la maquina de estados)
void updating();

// Importe con la moneda de Texts.h, p. ej. "R$ 1.234,50"
String money(int32_t cents);

}  // namespace screens
