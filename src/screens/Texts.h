// Textos e importes de las pantallas. Cada demo puede tener su idioma y moneda:
// para cambiarlos, basta con editar este archivo.
// Demo 1: cafeteria en Brasil, portugues y reales.
#pragma once

namespace txt {

// Moneda: "R$ 1.234,56"
constexpr const char* CURRENCY_PREFIX = "R$ ";
constexpr const char* CURRENCY_SUFFIX = "";
constexpr char THOUSANDS = '.';
constexpr char DECIMALS = ',';

constexpr const char* TABLE = "Mesa ";
constexpr const char* ORDER = "Pedido ";

// MENU
constexpr const char* MENU_TITLE = "Card\xC3\xA1pio";
constexpr const char* MENU_LINE1 = "Aponte a c\xC3\xA2mera";
constexpr const char* MENU_LINE2 = "para ver o card\xC3\xA1pio";
constexpr const char* MENU_NO_URL = "Sem endere\xC3\xA7o do card\xC3\xA1pio";

// CHARGE / PARTIAL
constexpr const char* CHARGE_TITLE = "Total a pagar";
constexpr const char* CHARGE_QR = "Pague com Pix";
constexpr const char* PARTIAL_TITLE = "Pendente";
constexpr const char* PARTIAL_PAID = "Pago ";
constexpr const char* PARTIAL_OF = " de ";
constexpr const char* PARTIAL_HINT = "Use o QR ao lado";
constexpr const char* PARTIAL_QR = "Pague o restante";
// Cuenta dividida
constexpr const char* SPLIT_TITLE = "Conta dividida";
constexpr const char* SPLIT_OF = " de ";
constexpr const char* SPLIT_PAID = " partes pagas";
constexpr const char* SPLIT_PER = " por pessoa";
constexpr const char* SPLIT_QR = "Pague sua parte";
constexpr const char* QR_TOO_LONG_1 = "QR muito";
constexpr const char* QR_TOO_LONG_2 = "longo";

// PAID
constexpr const char* PAID_TITLE = "Pagamento aprovado";
constexpr const char* PAID_THANKS = "Obrigado pela visita!";

// FEEDBACK (tras el pago)
constexpr const char* FEEDBACK_LINE1 = "Avalie e ganhe";
constexpr const char* FEEDBACK_BIG = "10%";
constexpr const char* FEEDBACK_LINE2 = "de desconto na";
constexpr const char* FEEDBACK_LINE3 = "pr\xC3\xB3xima visita";

// WAITER
constexpr const char* WAITER_TITLE = "Gar\xC3\xA7om chamado";
constexpr const char* WAITER_LINE = "J\xC3\xA1 vamos atend\xC3\xAA-lo";
constexpr const char* BILL_TITLE = "Conta solicitada";
constexpr const char* BILL_LINE = "O gar\xC3\xA7om j\xC3\xA1 traz a conta";
constexpr const char* WAITER_ACK_TITLE = "Aviso recebido";
constexpr const char* WAITER_ACK_LINE = "O gar\xC3\xA7om est\xC3\xA1 a caminho";

// OFFLINE
constexpr const char* OFFLINE_TITLE = "Sem conex\xC3\xA3o";
constexpr const char* OFFLINE_LINE = "Tentando reconectar...";
constexpr const char* OFFLINE_NET = "Rede: ";

// Actualizacion por WiFi
constexpr const char* UPDATE_TITLE = "Atualizando";
constexpr const char* UPDATE_LINE = "N\xC3\xA3o desligue o Dot";

}  // namespace txt
