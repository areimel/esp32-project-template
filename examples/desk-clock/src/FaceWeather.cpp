// Weather: icon, big temperature, label, H/L, humidity, wind and data age.
#include <math.h>
#include <stdio.h>

#include "Draw.h"
#include "FaceKit.h"

namespace {
using namespace Theme;

void centered(Display& display, const char* a, const char* b) {
  M5Canvas& c = facekit::begin(display);
  display.header("WEATHER", nullptr, -1, false);
  const int y = draw::height() / 2 - 14;
  facekit::centerFit(c, y, a, INK, 2);
  if (b) facekit::centerFit(c, y + 20, b, DIM, 2);
  display.push();
}

void ageText(char* out, size_t cap, uint32_t sec) {
  if (sec < 60) snprintf(out, cap, "UPDATED JUST NOW");
  else if (sec < 3600) snprintf(out, cap, "UPDATED %u MIN AGO", (unsigned)(sec / 60));
  else snprintf(out, cap, "UPDATED %u H AGO", (unsigned)(sec / 3600));
}

void drawWeather(Display& display, const Model& m) {
  const WeatherView& wx = m.wx;
  if (!wx.enabled) return centered(display, "WEATHER OFF", nullptr);
  if (!wx.hasLocation) return centered(display, "SET LOCATION", "IN secrets.yaml");
  if (!wx.now.valid) {
    return centered(display, m.wifi == Wifi::Connected ? "FETCHING..." : "WAITING FOR WIFI", nullptr);
  }
  M5Canvas& c = facekit::begin(display);
  const int w = draw::width(), h = draw::height();
  const weather::Now& n = wx.now;
  const bool tall = h >= 200;
  display.header("WEATHER", wx.fetching ? "UPDATING" : nullptr, -1, false);

  const int top = h * 9 / 20, topY = 20;
  const int iconSize = top - 4;
  facekit::weatherIcon(c, weather::iconFor(n.code), w / 4, topY + top / 2, iconSize);
  char buf[32];
  snprintf(buf, sizeof buf, "%d%c", (int)lroundf(n.temp), wx.metric ? 'C' : 'F');
  const int ts = draw::fitSize(buf, w / 2 - 8, top / 8 < 6 ? top / 8 : 6, 1);
  draw::labelCenter(c, w * 3 / 4, topY + (top - 8 * ts) / 2, buf, INK, ts, 1);

  int y = topY + top + 6;
  y += facekit::centerFit(c, y, weather::labelFor(n.code), ACCENT, tall ? 2 : 1) + (tall ? 8 : 5);

  const int rs = tall ? 2 : 1, pitch = 8 * rs + (tall ? 8 : 4);
  char hl[20], hum[12], wind[20];
  snprintf(hl, sizeof hl, "H%d L%d", (int)lroundf(n.tempMax), (int)lroundf(n.tempMin));
  snprintf(hum, sizeof hum, "HUM %d%%", n.humidity);
  snprintf(wind, sizeof wind, "WIND %d %s", (int)lroundf(n.wind), wx.metric ? "KM/H" : "MPH");
  draw::label(c, 8, y, hl, INK, rs, 1);
  draw::labelRight(c, w - 8, y, hum, INK, rs, 1);
  draw::label(c, 8, y + pitch, wind, INK, rs, 1);

  char age[24];
  ageText(age, sizeof age, wx.ageSec);
  const int fy = h - 11;
  draw::hline(c, 8, fy - 5, w - 16, LINE);
  if (wx.failed) draw::label(c, 8, fy, "STALE", ALERT, 1, 1);
  draw::labelRight(c, w - 8, fy, age, DIM, 1, 1);
  display.push();
}

void refresh(Model& m) { m.refreshWeather = true; }
}  // namespace

extern const Face kFaceWeather = {"weather", drawWeather, refresh};
