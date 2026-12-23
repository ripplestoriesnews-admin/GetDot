// Maquina de estados del DOT: la unica que decide transiciones y timeouts.
// Las pantallas solo leen el Model; el transporte solo entrega comandos.
#pragma once
#include <Arduino.h>

#include "protocol/Protocol.h"

enum class State : uint8_t { Idle, Menu, Charge, Partial, Paid, Waiter, Offline, Feedback };

const char* stateName(State s);

struct Order {
  String id, title, qr, footer, qrTitle;
  String detail[2];
  int32_t total = 0, paid = 0, pending = 0;
  uint8_t shares = 0, sharesPaid = 0;  // cuenta dividida a partes iguales (0 = no)
};

struct NetInfo {
  bool connected = false;
  int rssi = 0;
  int battery = -1;
  bool charging = false;
  String ip, ssid, hostname;
};

// Carta de la demo: la manda la web (set_menu / show_menu)
struct Menu {
  String url, title;
  String lines[2];
};

struct Model {
  State state = State::Idle;
  String table;
  Menu menu;
  Order order;
  bool hasOrder = false;
  int32_t paidAmount = 0;    // importe mostrado en PAID
  String feedbackUrl;        // FEEDBACK: QR de valoracion tras el pago (lo manda la web)
  bool waiterAcked = false;  // WAITER: el camarero ha confirmado
  bool billRequested = false;  // WAITER: se ha pedido la cuenta (no solo llamar)
  bool callActive = false;     // llamada al camarero sin atender (dura mas que la pantalla)
  NetInfo net;
};

class StateMachine {
 public:
  void begin(const String& table);

  // Aplica un comando recibido. Devuelve false si no se puede aplicar.
  bool apply(const proto::Command& cmd, String& error);

  // Boton principal del Dot: en reposo muestra la carta; en el resto de
  // estados llama al camarero.
  // Con la carta en pantalla, pide la cuenta.
  enum class ButtonAction : uint8_t { None, MenuShown, BillRequest, WaiterCall };
  ButtonAction mainButton();

  // Llamada al camarero. Devuelve true si hay que enviar el aviso.
  bool waiterCall();
  // El cliente cancela la llamada. Devuelve true si habia una que cancelar.
  bool cancelWaiter();
  // Peticion de la cuenta (boton o web). Devuelve true si hay que avisar.
  bool billRequest();

  // Cambio de conexion. immediate = sin periodo de gracia (arranque).
  void setConnected(bool connected, bool immediate = false);
  void setNetInfo(const NetInfo& n);  // no fuerza redibujado

  void tick();  // timeouts; llamar en cada loop()

  const Model& model() const { return m_; }
  State state() const { return m_.state; }

  bool takeDirty();         // hay que redibujar
  bool takeStateChanged();  // ha cambiado el estado (para publicar status)

 private:
  void go(State s);
  void clearOrder();
  State resumeTarget() const;
  State waiterDoneTarget() const;
  void setCall(bool on);

  Model m_;
  State waiterReturn_ = State::Idle;
  State offlineReturn_ = State::Idle;
  uint32_t enteredAt_ = 0;
  uint32_t callAt_ = 0;
  uint32_t disconnectedAt_ = 0;
  bool dirty_ = true;
  bool stateChanged_ = true;
};
