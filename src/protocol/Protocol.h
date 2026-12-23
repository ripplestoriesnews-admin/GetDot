// Mensajes JSON entre el DOT y las web apps. Independiente del transporte.
// Los importes van siempre en centimos (enteros). El DOT no calcula nada:
// solo da formato a lo que recibe.
//
// Hacia el DOT:
//   {"type":"show_charge","order":"A7F2","table":"12","title":"Total a pagar",
//    "total":2965,"detail":["Propina 10 %: 2,70 €","4 pers. · 7,41 € c/u"],
//    "qr":"https://.../pagar?o=A7F2&d=dot01","footer":"Pedido A7F2"}
//   {"type":"payment_update","order":"A7F2","total":2965,"paid":1000,"pending":1965}
// Cuenta dividida a partes iguales (opcional en show_charge y payment_update):
//   "shares":4,"shares_paid":2   -> el Dot dibuja una fila de 4 casillas, 2 llenas
//   "shares":0                   -> sin dividir
//   {"type":"payment_done","order":"A7F2","amount":2965,"feedback":"https://.../p.html?f=A7F2"}
//      feedback (opcional): tras PAID el Dot muestra ese QR de valoracion (FEEDBACK)
//   {"type":"reset","table":"12"}            (table opcional)
//   {"type":"show_menu","qr":"https://.../menu.html","title":"Cardapio",
//    "detail":["Aponte a camera","para ver o cardapio"]}   (todo opcional)
//   {"type":"set_menu", ...mismos campos}    guarda la carta sin mostrarla;
//                                            el boton del Dot en reposo la muestra
// Textos opcionales en show_charge: "qr_title" (encima del QR).
// Si no vienen, se usan los de screens/Texts.h.
//   {"type":"request_bill","source":"web"}   el cliente pide la cuenta desde la web
//   {"type":"call_waiter","source":"web"}    el cliente llama al camarero desde la web
//   {"type":"cancel_waiter","source":"web"}  el cliente cancela la llamada
//   {"type":"waiter_ack"}                    el camarero va (cierra la llamada)
//   {"type":"debug_button","key":3,"long":false}   (solo pruebas)
//
// Desde el DOT:
//   {"type":"waiter_call","dot":"dot01","table":"12","order":"A7F2"}
//   {"type":"button","dot":"dot01","key":3,"long":false}
//   {"type":"menu_shown","dot":"dot01","table":"12"}
//   {"type":"bill_request","dot":"dot01","table":"12","source":"dot"|"web"}
//   {"type":"waiter_cancel","dot":"dot01","table":"12","source":"web"}
//   {"type":"status","dot":"dot01","state":"CHARGE","call":true,...}
//     call = hay una llamada al camarero sin atender
#pragma once
#include <Arduino.h>

namespace proto {

enum class CmdType : uint8_t {
  Unknown,
  ShowCharge,
  ShowMenu,
  SetMenu,
  RequestBill,
  CallWaiter,
  CancelWaiter,
  PaymentUpdate,
  PaymentDone,
  Reset,
  WaiterAck,
  DebugButton,
};

constexpr int32_t NONE = -1;

struct Command {
  CmdType type = CmdType::Unknown;
  String order, table, title, qr, footer, qrTitle, source, feedback;
  String detail[2];
  int32_t total = NONE, paid = NONE, pending = NONE, amount = NONE;
  int32_t shares = NONE, sharesPaid = NONE;
  uint8_t key = 0;
  bool longPress = false;
};

// Devuelve false y rellena error si el mensaje no es valido.
bool parse(const char* json, size_t len, Command& out, String& error);

struct Status {
  const char* state;
  String table, order, ip, transport;
  String nfc, nfcUrl, i2c, nfcDiag;  // estado del chip NFC y URL que lleva
  bool call;  // llamada al camarero sin atender
  int rssi;
  int battery;
  int batteryMv = -1;  // tension de la bateria en mV
  int adc = -1;        // lectura media de A0 (para calibrar)
  bool charging = false;
  uint32_t uptimeS;
  uint32_t heap;
  uint32_t heapMin;   // minimo de memoria libre desde el arranque
  uint32_t maxBlock;  // mayor bloque libre (fragmentacion)
  String reset;       // motivo del ultimo reinicio (y excepcion, si la hubo)
};

String waiterCall(const String& table, const String& order, const char* source = nullptr);
String simpleEvent(const char* type, const String& table, const char* source = nullptr);
String buttonEvent(uint8_t key, bool longPress);
String status(const Status& s);

}  // namespace proto
