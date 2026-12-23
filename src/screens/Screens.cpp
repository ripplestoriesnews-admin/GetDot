#include "screens/Screens.h"

#include "diag/Log.h"

#include "assets/Logo.h"
#include "config.h"
#include "display/Display.h"
#include "display/Icons.h"
#include "power/Power.h"
#include "screens/Texts.h"

using gfx::Align;
using gfx::Font;

namespace screens {

namespace {

// Maquetacion calculada a partir del tamano de la pantalla, para poder
// adaptarla a otros paneles (p. ej. 1,54" 200x200) sin tocar cada pantalla.
struct Layout {
  int16_t W, H;
  int16_t M;        // margen lateral
  int16_t headerY;  // linea bajo la cabecera
  int16_t footerY;  // linea sobre el pie
  int16_t footerBase;
  int16_t qrCol;    // ancho de la columna del QR
  int16_t qrX;
  int16_t colW;     // ancho de la columna izquierda
};

Layout layout() {
  Layout l;
  l.W = gfx::width();
  l.H = gfx::height();
  l.M = 8;
  l.headerY = 19;
  l.footerY = l.H - 24;
  l.footerBase = l.H - 8;
  l.qrCol = min<int16_t>(l.W * 38 / 100, l.footerY - l.headerY - 20);
  l.qrX = l.W - l.M - l.qrCol;
  l.colW = l.qrX - 2 * l.M;
  return l;
}

const Font AMOUNT_FONTS[] = {Font::Huge, Font::H1, Font::H2};
const Font LINE_FONTS[] = {Font::Body, Font::Small};

void header(const Layout& l, const Model& m) {
  gfx::text(Font::BodyBold, l.M, 14, txt::TABLE + m.table);
  int16_t x = l.W - l.M - icons::wifiWidth();
  icons::wifi(x, 3, m.net.rssi, m.net.connected);
  if (m.net.battery >= 0) icons::battery(x - 32, 3, power::batteryLevel(m.net.battery), m.net.charging);
  gfx::hline(0, l.headerY, l.W);
}

void footer(const Layout& l, const String& left, const String& right) {
  gfx::hline(0, l.footerY, l.W);
  if (left.length()) gfx::text(Font::Small, l.M, l.footerBase, left);
  if (right.length()) {
    gfx::text(Font::Small, l.W - l.M, l.footerBase, right, Align::Right);
  }
}

// Linea de texto que se reduce y, si aun no cabe, se recorta.
void fitLine(int16_t x, int16_t y, int16_t maxW, const String& s) {
  if (!s.length()) return;
  Font f = gfx::fit(s, maxW, LINE_FONTS, 2);
  gfx::text(f, x, y, gfx::ellipsize(f, s, maxW));
}

void amount(int16_t x, int16_t y, int16_t maxW, int32_t cents) {
  String s = money(cents);
  gfx::text(gfx::fit(s, maxW, AMOUNT_FONTS, 3), x, y, s);
}

void qrColumn(const Layout& l, const String& caption, const String& url) {
  int16_t cx = l.qrX + l.qrCol / 2;
  gfx::text(Font::SmallBold, cx, l.headerY + 14, caption, Align::Center);
  int16_t top = l.headerY + 18;
  if (!gfx::qr(l.qrX, top, l.qrCol, l.footerY - top - 2, url)) {
    gfx::text(Font::Small, cx, top + 40, txt::QR_TOO_LONG_1, Align::Center);
    gfx::text(Font::Small, cx, top + 54, txt::QR_TOO_LONG_2, Align::Center);
  }
}

String orderFooter(const Model& m) {
  if (m.order.footer.length()) return m.order.footer;
  if (m.order.id.length()) return txt::ORDER + m.order.id;
  return String();
}

}  // namespace

String money(int32_t cents) {
  bool neg = cents < 0;
  uint32_t c = neg ? -cents : cents;
  String units = String(c / 100);
  for (int i = units.length() - 3; i > 0; i -= 3) units = units.substring(0, i) + txt::THOUSANDS + units.substring(i);
  uint32_t dec = c % 100;
  return String(neg ? "-" : "") + txt::CURRENCY_PREFIX + units + txt::DECIMALS + (dec < 10 ? "0" : "") +
         String(dec) + txt::CURRENCY_SUFFIX;
}

void idle(const Model& m) {
  // Minimalista: solo la marca, centrada
  Layout l = layout();
  assets::drawBrand(l.W / 2, l.H / 2);
  if (cfg::SHOW_IP_ON_IDLE && m.net.ip.length()) {
    gfx::text(Font::Small, l.W / 2, l.footerBase, m.net.ip, Align::Center);
  }
}

void menu(const Model& m) {
  Layout l = layout();
  header(l, m);
  const Menu& mn = m.menu;
  bool custom = mn.lines[0].length() || mn.lines[1].length();
  gfx::text(Font::H1, l.M, 58, mn.title.length() ? mn.title : String(txt::MENU_TITLE));
  fitLine(l.M, 86, l.colW, custom ? mn.lines[0] : String(txt::MENU_LINE1));
  fitLine(l.M, 104, l.colW, custom ? mn.lines[1] : String(txt::MENU_LINE2));
  if (mn.url.length()) {
    int16_t top = l.headerY + 6;
    gfx::qr(l.qrX, top, l.qrCol, l.H - top - 6, mn.url);
  } else {
    fitLine(l.M, 136, l.colW, txt::MENU_NO_URL);
  }
}

void charge(const Model& m) {
  if (m.order.shares > 1) return split(m);
  Layout l = layout();
  header(l, m);
  gfx::text(Font::Body, l.M, 40, m.order.title.length() ? m.order.title : String(txt::CHARGE_TITLE));
  amount(l.M, 76, l.colW, m.order.total);
  fitLine(l.M, 102, l.colW, m.order.detail[0]);
  fitLine(l.M, 120, l.colW, m.order.detail[1]);
  qrColumn(l, m.order.qrTitle.length() ? m.order.qrTitle : String(txt::CHARGE_QR), m.order.qr);
  footer(l, orderFooter(m), String());
}

// Cuenta dividida: pendiente, "2 de 4 partes pagas", casillas y lo que toca a cada uno
void split(const Model& m) {
  Layout l = layout();
  header(l, m);
  const Order& o = m.order;
  gfx::text(Font::Body, l.M, 40, txt::SPLIT_TITLE);
  amount(l.M, 76, l.colW, o.pending);
  fitLine(l.M, 96, l.colW, String(o.sharesPaid) + txt::SPLIT_OF + String(o.shares) + txt::SPLIT_PAID);
  // Una casilla por parte; las pagadas, rellenas
  Adafruit_GFX& d = gfx::canvas();
  int16_t gap = o.shares > 6 ? 3 : 5, by = 104, bh = 16;
  int16_t bw = (l.colW - gap * (o.shares - 1)) / o.shares;
  for (uint8_t i = 0; i < o.shares; i++) {
    int16_t bx = l.M + i * (bw + gap);
    if (i < o.sharesPaid) d.fillRoundRect(bx, by, bw, bh, 3, gfx::BLACK);
    else {
      d.drawRoundRect(bx, by, bw, bh, 3, gfx::BLACK);
      d.drawRoundRect(bx + 1, by + 1, bw - 2, bh - 2, 2, gfx::BLACK);
    }
  }
  uint8_t left = o.shares > o.sharesPaid ? o.shares - o.sharesPaid : 1;
  int32_t each = (o.pending + left - 1) / left;
  fitLine(l.M, 140, l.colW, money(each) + txt::SPLIT_PER);
  qrColumn(l, txt::SPLIT_QR, o.qr);
  footer(l, orderFooter(m), String());
}

void partial(const Model& m) {
  if (m.order.shares > 1) return split(m);
  Layout l = layout();
  header(l, m);
  const Order& o = m.order;
  gfx::text(Font::Body, l.M, 40, txt::PARTIAL_TITLE);
  amount(l.M, 76, l.colW, o.pending);
  fitLine(l.M, 98, l.colW, txt::PARTIAL_PAID + money(o.paid) + txt::PARTIAL_OF + money(o.total));
  // Barra de progreso
  Adafruit_GFX& d = gfx::canvas();
  int16_t by = 106, bh = 10;
  d.drawRect(l.M, by, l.colW, bh, gfx::BLACK);
  if (o.total > 0) {
    int32_t inner = l.colW - 4;
    int16_t w = (int16_t)(inner * constrain(o.paid, 0, o.total) / o.total);
    if (w > 0) d.fillRect(l.M + 2, by + 2, w, bh - 4, gfx::BLACK);
  }
  fitLine(l.M, 136, l.colW, txt::PARTIAL_HINT);
  qrColumn(l, txt::PARTIAL_QR, o.qr);
  footer(l, orderFooter(m), String());
}

void paid(const Model& m) {
  Layout l = layout();
  header(l, m);
  int16_t cx = l.W / 2;
  icons::check(cx, l.headerY + 33, 25);
  gfx::text(Font::H1, cx, l.headerY + 91, txt::PAID_TITLE, Align::Center);
  if (m.paidAmount > 0) {
    gfx::text(Font::H2, cx, l.headerY + 117, money(m.paidAmount), Align::Center);
  }
  gfx::text(Font::Body, cx, l.H - 10, txt::PAID_THANKS, Align::Center);
}

void waiter(const Model& m) {
  Layout l = layout();
  header(l, m);
  int16_t cx = l.W / 2;
  icons::bell(cx, l.headerY + 10, 52);
  if (m.waiterAcked) {
    gfx::text(Font::H1, cx, l.headerY + 95, txt::WAITER_ACK_TITLE, Align::Center);
    gfx::text(Font::Body, cx, l.headerY + 120, txt::WAITER_ACK_LINE, Align::Center);
  } else if (m.billRequested) {
    gfx::text(Font::H1, cx, l.headerY + 95, txt::BILL_TITLE, Align::Center);
    gfx::text(Font::Body, cx, l.headerY + 120, txt::BILL_LINE, Align::Center);
  } else {
    gfx::text(Font::H1, cx, l.headerY + 95, txt::WAITER_TITLE, Align::Center);
    gfx::text(Font::Body, cx, l.headerY + 120, txt::WAITER_LINE, Align::Center);
  }
}

void feedback(const Model& m) {
  Layout l = layout();
  header(l, m);
  gfx::text(Font::Body, l.M, 44, txt::FEEDBACK_LINE1);
  gfx::text(Font::Huge, l.M, 92, txt::FEEDBACK_BIG);
  gfx::text(Font::Body, l.M, 118, txt::FEEDBACK_LINE2);
  gfx::text(Font::Body, l.M, 138, txt::FEEDBACK_LINE3);
  int16_t top = l.headerY + 6;
  gfx::qr(l.qrX, top, l.qrCol, l.H - top - 6, m.feedbackUrl);
}

void offline(const Model& m) {
  Layout l = layout();
  int16_t s = 3;
  icons::wifi(l.W / 2 - icons::wifiWidth(s) / 2, 26, 0, false, s);
  gfx::text(Font::H1, l.W / 2, 100, txt::OFFLINE_TITLE, Align::Center);
  gfx::text(Font::Body, l.W / 2, 124, txt::OFFLINE_LINE, Align::Center);
  footer(l, m.net.ssid.length() ? txt::OFFLINE_NET + m.net.ssid : String(),
         String("DOT ") + cfg::DOT_ID);
}

namespace {

bool drawnOnce = false;
uint8_t partialsInRow = 0;

// Politica de refresco: parcial durante el cobro; completo en los estados de
// reposo (nadie mira y se limpian los fantasmas) y cada MAX_PARTIALS parciales.
bool choosePartial(State next) {
  if (!cfg::PARTIAL_REFRESH || !drawnOnce) return false;
  if (next == State::Idle || next == State::Offline) return false;
  return partialsInRow < cfg::MAX_PARTIALS;
}

}  // namespace

void updating() {
  Layout l = layout();
  gfx::clear();
  gfx::text(Font::H1, l.W / 2, 82, txt::UPDATE_TITLE, Align::Center);
  gfx::text(Font::Body, l.W / 2, 108, txt::UPDATE_LINE, Align::Center);
  gfx::flush(drawnOnce && cfg::PARTIAL_REFRESH);
}

bool hasHeader(State s) { return s != State::Idle && s != State::Offline; }

void render(const Model& m, bool netOnly) {
  uint32_t t0 = millis();
  bool usePartial = netOnly ? cfg::PARTIAL_REFRESH && drawnOnce && partialsInRow < cfg::MAX_PARTIALS
                            : choosePartial(m.state);
  gfx::clear();
  switch (m.state) {
    case State::Idle:    idle(m); break;
    case State::Menu:    menu(m); break;
    case State::Charge:  charge(m); break;
    case State::Partial: partial(m); break;
    case State::Paid:    paid(m); break;
    case State::Waiter:  waiter(m); break;
    case State::Offline: offline(m); break;
    case State::Feedback: feedback(m); break;
  }
  gfx::flush(usePartial);
  drawnOnce = true;
  partialsInRow = usePartial ? partialsInRow + 1 : 0;
  diag::log("pantalla %s %s", stateName(m.state), usePartial ? "parcial" : "COMPLETA");
}

}  // namespace screens
