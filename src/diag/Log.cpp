#include "diag/Log.h"

#include <Ticker.h>
#include <stdarg.h>

extern "C" {
#include <user_interface.h>
}

namespace diag {

namespace {
constexpr size_t LINES = 24, WIDTH = 64;  // ~1,5 KB: la memoria va justa con TLS
char buf_[LINES][WIDTH];
size_t next_ = 0, count_ = 0;

constexpr uint32_t LOOP_STUCK_MS = 60000;
constexpr uint32_t RTC_OFFSET = 96;  // en palabras; el principio lo usa el OTA
constexpr uint32_t MAGIC = 0xD07C0DE5;
const char* const NAMES[P_COUNT] = {"setup", "ota",      "wifi",    "mqtt",   "mqtt-conexion",
                                    "http",  "botones",  "leds",    "nfc",    "pantalla",
                                    "estado", "reposo",  "fin"};

struct Rtc {
  uint32_t magic;
  uint32_t phase;
  uint32_t hung;    // 1 si lo reinicio nuestro perro guardian
  uint32_t uptime;  // segundos desde el arranque al colgarse
};
Rtc rtc_ = {MAGIC, P_SETUP, 0, 0};
volatile uint32_t loopAt_ = 0;
Ticker ticker_;

void saveRtc() { ESP.rtcUserMemoryWrite(RTC_OFFSET, reinterpret_cast<uint32_t*>(&rtc_), sizeof(rtc_)); }

void check() {
  // Una subida OTA bloquea el loop a proposito mientras dura
  if (rtc_.phase == P_OTA || millis() - loopAt_ < LOOP_STUCK_MS) return;
  rtc_.hung = 1;
  rtc_.uptime = millis() / 1000;
  saveRtc();
  system_restart();  // desde el temporizador no se puede usar ESP.restart()
}
}  // namespace

void log(const char* fmt, ...) {
  uint32_t s = millis() / 1000;
  char* line = buf_[next_];
  int n = snprintf(line, WIDTH, "%3lu:%02lu:%02lu ", s / 3600, s / 60 % 60, s % 60);
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(line + n, WIDTH - n, fmt, ap);
  va_end(ap);
  Serial.println(line);
  next_ = (next_ + 1) % LINES;
  if (count_ < LINES) count_++;
}

String dump() {
  String out;
  out.reserve(count_ * 40);
  for (size_t i = 0; i < count_; i++) {
    out += buf_[(next_ + LINES - count_ + i) % LINES];
    out += '\n';
  }
  return out;
}

void phase(Phase p) {
  if (rtc_.phase == p) return;
  rtc_.phase = p;
  saveRtc();  // por si salta el watchdog del chip y no da tiempo a mas
}

void loopDone() {
  phase(P_END);
  loopAt_ = millis();
}

void startWatchdog() {
  loopAt_ = millis();
  ticker_.attach_ms(5000, check);
}

String hangReport(bool chipWatchdog) {
  Rtc prev;
  ESP.rtcUserMemoryRead(RTC_OFFSET, reinterpret_cast<uint32_t*>(&prev), sizeof(prev));
  String out;
  bool valid = prev.magic == MAGIC && prev.phase < P_COUNT;
  if (valid && prev.hung) {
    uint32_t s = prev.uptime;
    char b[64];
    snprintf(b, sizeof(b), "colgado en %s a %lu:%02lu:%02lu", NAMES[prev.phase], s / 3600,
             s / 60 % 60, s % 60);
    out = b;
  } else if (valid && chipWatchdog) {
    out = String("watchdog en ") + NAMES[prev.phase];
  }
  rtc_ = {MAGIC, P_SETUP, 0, 0};
  saveRtc();
  return out;
}

}  // namespace diag
