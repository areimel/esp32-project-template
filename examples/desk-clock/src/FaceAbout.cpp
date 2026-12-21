// One dense page of chip, memory, network and uptime facts.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "Draw.h"
#include "FaceKit.h"

namespace {
using namespace Theme;

struct Rows {
  M5Canvas& c;
  int y, pitch, bottom;
  void add(const char* name, const char* fmt, ...) {
    if (y + 8 > bottom) return;
    char v[40];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(v, sizeof v, fmt, ap);
    va_end(ap);
    draw::label(c, 8, y, name, DIM, 1, 1);
    draw::labelRight(c, draw::width() - 8, y, v, INK, 1, 1);
    y += pitch;
  }
};

void drawAbout(Display& display, const Model& m) {
  M5Canvas& c = facekit::begin(display);
  const SystemView& s = m.sys;
  const int h = draw::height();
  display.header("ABOUT", nullptr, -1, false);
  Rows r{c, 22, h >= 200 ? 13 : 10, h - 14};
  char a[16], b[16], ssid[19];

  r.add("CHIP", "%s REV %u", s.chip, (unsigned)s.chipRev);
  r.add("CORES / MHZ", "%u / %u", (unsigned)s.cores, (unsigned)s.cpuMhz);
  facekit::fmtBytes(a, sizeof a, s.flashBytes);
  r.add("FLASH", "%s %s", a, s.flashMode);
  facekit::fmtBytes(a, sizeof a, s.sketchBytes);
  facekit::fmtBytes(b, sizeof b, s.sketchFreeBytes);
  r.add("SKETCH USED / FREE", "%s / %s", a, b);
  facekit::fmtBytes(a, sizeof a, s.heapFree);
  facekit::fmtBytes(b, sizeof b, s.heapMin);
  r.add("HEAP FREE / MIN", "%s / %s", a, b);
  facekit::fmtBytes(a, sizeof a, s.heapMaxBlock);
  r.add("MAX BLOCK", "%s", a);
  if (s.psramBytes) {
    facekit::fmtBytes(a, sizeof a, s.psramBytes);
    r.add("PSRAM", "%s", a);
  } else {
    r.add("PSRAM", "NONE");
  }
  r.add("MAC", "%s", s.mac);
  if (m.wifi == Wifi::Connected) {
    snprintf(ssid, sizeof ssid, "%s", m.ssid);
    r.add("WIFI", "%s %d DBM", ssid, m.rssi);
  } else {
    r.add("WIFI", "%s", m.wifi == Wifi::Connecting ? "CONNECTING"
                         : m.wifi == Wifi::NoCredentials ? "NEEDS SETUP" : "OFF");
  }
  r.add("IP", "%s", m.ip[0] ? m.ip : "--");
  r.add("BT", "CLASSIC+BLE (OFF)");
  r.add("SOUND", "NONE");
  if (s.touchRaw < 0) r.add("TOUCH", "N/A");
  else r.add("TOUCH RAW / BASE", "%d / %d", s.touchRaw, s.touchBaseline);
  r.add("BRIGHT", "%u", (unsigned)s.brightness);
  const uint32_t t = s.uptimeSec;
  r.add("UPTIME", "%ud %uh %um %us", (unsigned)(t / 86400), (unsigned)(t / 3600 % 24),
        (unsigned)(t / 60 % 60), (unsigned)(t % 60));
  r.add("RESET", "%s", s.resetReason);
  draw::labelCenter(c, draw::width() / 2, h - 10, "HOLD: BRIGHTNESS", ACCENT, 1, 1);
  display.push();
}

void cycle(Model& m) { m.cycleBrightness = true; }
}  // namespace

extern const Face kFaceAbout = {"about", drawAbout, cycle};
