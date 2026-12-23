#include "state/StateMachine.h"
#include "diag/Log.h"

#include "config.h"

const char* stateName(State s) {
  switch (s) {
    case State::Idle:    return "IDLE";
    case State::Menu:    return "MENU";
    case State::Charge:  return "CHARGE";
    case State::Partial: return "PARTIAL";
    case State::Paid:    return "PAID";
    case State::Waiter:  return "WAITER";
    case State::Offline: return "OFFLINE";
    case State::Feedback: return "FEEDBACK";
  }
  return "?";
}

void StateMachine::begin(const String& table) {
  m_ = Model();
  m_.table = table;
  enteredAt_ = millis();
  dirty_ = stateChanged_ = true;
}

void StateMachine::go(State s) {
  if (s != m_.state) {
    diag::log("estado %s -> %s", stateName(m_.state), stateName(s));
    stateChanged_ = true;
  }
  m_.state = s;
  enteredAt_ = millis();
  dirty_ = true;
}

void StateMachine::clearOrder() {
  m_.order = Order();
  m_.hasOrder = false;
}

// Estado al que volver tras WAITER u OFFLINE: depende solo del pedido.
State StateMachine::resumeTarget() const {
  if (!m_.hasOrder) return State::Idle;
  return m_.order.paid > 0 ? State::Partial : State::Charge;
}

// Al salir de WAITER: sin cuenta abierta, vuelve a la carta si se llamo desde ella
State StateMachine::waiterDoneTarget() const {
  return !m_.hasOrder && waiterReturn_ == State::Menu ? State::Menu : resumeTarget();
}

void StateMachine::setCall(bool on) {
  if (m_.callActive == on) return;
  m_.callActive = on;
  if (on) callAt_ = millis();
  stateChanged_ = true;  // para publicar el status con el nuevo "call"
  Serial.printf("[camarero] llamada %s\n", on ? "activa" : "cerrada");
}

bool StateMachine::apply(const proto::Command& c, String& error) {
  using proto::CmdType;
  if (c.table.length()) m_.table = c.table;

  switch (c.type) {
    case CmdType::ShowCharge: {
      Order o;
      o.id = c.order;
      o.title = c.title;
      o.qrTitle = c.qrTitle;
      o.qr = c.qr;
      o.footer = c.footer;
      o.detail[0] = c.detail[0];
      o.detail[1] = c.detail[1];
      o.total = c.total;
      o.paid = 0;
      o.pending = c.total;
      if (c.shares > 1) {
        o.shares = (uint8_t)min<int32_t>(c.shares, cfg::MAX_SHARES);
        o.sharesPaid = (uint8_t)constrain(c.sharesPaid, 0, (int32_t)o.shares);
      }
      m_.order = o;
      m_.hasOrder = true;
      m_.feedbackUrl = String();
      go(State::Charge);
      return true;
    }

    case CmdType::PaymentUpdate: {
      Order& o = m_.order;
      if (c.order.length()) o.id = c.order;
      if (c.qr.length()) o.qr = c.qr;
      if (c.footer.length()) o.footer = c.footer;
      o.paid = c.paid;
      o.pending = c.pending;
      o.total = c.total >= 0 ? c.total : c.paid + c.pending;
      if (c.shares >= 0) o.shares = c.shares > 1 ? (uint8_t)min<int32_t>(c.shares, cfg::MAX_SHARES) : 0;
      if (c.sharesPaid >= 0) o.sharesPaid = (uint8_t)min<int32_t>(c.sharesPaid, o.shares);
      m_.hasOrder = true;
      if (o.pending <= 0) {
        if (c.feedback.length()) m_.feedbackUrl = c.feedback;
        m_.paidAmount = o.total;
        clearOrder();
        go(State::Paid);
      } else {
        if (!o.qr.length()) {
          error = "No hay QR: envia antes show_charge o incluye qr";
          return false;
        }
        go(State::Partial);
      }
      return true;
    }

    case CmdType::PaymentDone:
      m_.paidAmount = c.amount >= 0 ? c.amount : (m_.hasOrder ? m_.order.total : 0);
      m_.feedbackUrl = c.feedback;
      clearOrder();
      go(State::Paid);
      return true;

    case CmdType::ShowMenu:
    case CmdType::SetMenu: {
      Menu& mn = m_.menu;
      if (c.qr.length()) mn.url = c.qr;
      if (c.title.length()) mn.title = c.title;
      if (c.detail[0].length() || c.detail[1].length()) {
        mn.lines[0] = c.detail[0];
        mn.lines[1] = c.detail[1];
      }
      if (c.type == CmdType::ShowMenu) go(State::Menu);
      else if (m_.state == State::Menu) dirty_ = true;
      return true;
    }

    case CmdType::Reset:
      setCall(false);
      m_.feedbackUrl = String();
      clearOrder();
      go(State::Idle);
      return true;

    case CmdType::WaiterAck:
      m_.waiterAcked = true;
      setCall(false);
      go(State::Waiter);
      return true;

    default:
      error = "Comando no aplicable en la maquina de estados";
      return false;
  }
}

StateMachine::ButtonAction StateMachine::mainButton() {
  if (m_.state == State::Idle || m_.state == State::Feedback) {
    go(State::Menu);
    return ButtonAction::MenuShown;
  }
  if (m_.state == State::Menu) {
    return billRequest() ? ButtonAction::BillRequest : ButtonAction::None;
  }
  return waiterCall() ? ButtonAction::WaiterCall : ButtonAction::None;
}

bool StateMachine::waiterCall() {
  if (m_.state == State::Offline) return false;
  if (m_.state == State::Waiter) {
    // Ya en pantalla (p. ej. "conta solicitada"): solo abre la llamada si no la habia
    if (m_.callActive) return false;
    setCall(true);
    return true;
  }
  setCall(true);
  waiterReturn_ = m_.state == State::Menu ? State::Menu : State::Idle;
  m_.waiterAcked = false;
  m_.billRequested = false;
  go(State::Waiter);
  return true;
}

bool StateMachine::cancelWaiter() {
  if (!m_.callActive) return false;
  setCall(false);
  // Si la pantalla de "camarero avisado" sigue, se quita ya
  if (m_.state == State::Waiter && !m_.billRequested) go(waiterDoneTarget());
  return true;
}

bool StateMachine::billRequest() {
  if (m_.state == State::Offline) return false;
  if (m_.state == State::Waiter && m_.billRequested) return false;  // ya pedida
  if (m_.state != State::Waiter) {
    waiterReturn_ = m_.state == State::Menu ? State::Menu : State::Idle;
  }
  m_.waiterAcked = false;
  m_.billRequested = true;
  go(State::Waiter);
  return true;
}

void StateMachine::setConnected(bool connected, bool immediate) {
  bool was = m_.net.connected;
  m_.net.connected = connected;
  if (!connected) {
    if (was || immediate) disconnectedAt_ = millis();
    if (immediate && m_.state != State::Offline) go(State::Offline);
  } else if (m_.state == State::Offline) {
    go(resumeTarget());
  }
}

void StateMachine::setNetInfo(const NetInfo& n) {
  bool connected = m_.net.connected;
  m_.net = n;
  m_.net.connected = connected;
}

void StateMachine::tick() {
  uint32_t now = millis();
  uint32_t in = now - enteredAt_;
  if (m_.state == State::Paid && in >= cfg::PAID_SCREEN_MS) {
    // Con enlace de valoracion, el QR de "avalie e ganhe" antes del reposo
    go(m_.feedbackUrl.length() ? State::Feedback : State::Idle);
  } else if (m_.state == State::Feedback && in >= cfg::FEEDBACK_SCREEN_MS) {
    m_.feedbackUrl = String();
    go(State::Idle);
  } else if (m_.state == State::Menu && in >= cfg::MENU_SCREEN_MS) {
    go(State::Idle);
  } else if (m_.state == State::Waiter &&
             in >= (m_.billRequested ? cfg::BILL_SCREEN_MS : cfg::WAITER_SCREEN_MS)) {
    go(waiterDoneTarget());
  }
  if (m_.callActive && now - callAt_ >= cfg::WAITER_CALL_MAX_MS) setCall(false);
  if (!m_.net.connected && m_.state != State::Offline &&
      now - disconnectedAt_ >= cfg::OFFLINE_GRACE_MS) {
    go(State::Offline);
  }
}

bool StateMachine::takeDirty() {
  bool d = dirty_;
  dirty_ = false;
  return d;
}

bool StateMachine::takeStateChanged() {
  bool c = stateChanged_;
  stateChanged_ = false;
  return c;
}
