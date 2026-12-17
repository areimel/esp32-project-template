// Host screenshot tool: renders the template's screens with the unmodified
// Display and drawStatus code and writes PNGs.
//   program <board-id> <width> <height> <round 0|1> <mono 0|1> <outdir>
#include <stdio.h>
#include <stdlib.h>
#include <string>

#include "Display.h"
#include "StatusView.h"
#include "generated_config.h"

static bool writePng(M5GFX& gfx, const std::string& path) {
  size_t len = 0;
  void* png = gfx.createPng(&len, 0, 0, gfx.width(), gfx.height());
  if (!png) return false;
  FILE* f = fopen(path.c_str(), "wb");
  bool ok = f && fwrite(png, 1, len, f) == len;
  if (f) fclose(f);
  free(png);
  return ok;
}

int main(int argc, char** argv) {
  if (argc != 7) {
    fprintf(stderr, "usage: %s <board-id> <width> <height> <round 0|1> <mono 0|1> <outdir>\n", argv[0]);
    return 2;
  }
  const std::string id = argv[1], out = std::string(argv[6]) + "/" + id;
  const int w = atoi(argv[2]), h = atoi(argv[3]);
  const bool mono = atoi(argv[5]) != 0;  // round (argv[4]) is parsed for later layouts
  if (w <= 0 || h <= 0) return 2;

  M5GFX gfx;
  gfx.setColorDepth(mono ? 1 : 16);
  if (!gfx.createSprite(w, h)) return 1;

  Display display;
  display.begin(gfx, 128);

  StatusModel m;
  m.ble = BleStatus::Ready;
  m.wifi = WifiStatus::Connected;
  snprintf(m.ip, sizeof m.ip, "192.168.1.42");
  m.battery = 87;
  m.charging = false;
  m.lastAction = "NEXT";

  bool ok = true;
  display.splash(AppConfig::PROJECT_NAME, FIRMWARE_VERSION);  // delay() is a no-op here
  ok &= writePng(gfx, out + "-splash.png");
  drawStatus(display, m);
  ok &= writePng(gfx, out + "-status.png");
  display.holdProgress("CLEAR BONDS", 1500, false);
  ok &= writePng(gfx, out + "-hold.png");
  display.fatal("Example fault message: display self-test");
  ok &= writePng(gfx, out + "-fatal.png");
  return ok ? 0 : 1;
}
