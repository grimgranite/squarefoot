// =====================================================================
//  SQUAREFOOT - a creature that grows when you explore
//
//  Works on either of these boards (picked automatically when you compile):
//    Seeed Studio XIAO SAMD21  - board package "Seeed SAMD Boards",
//                                needs the FlashStorage library
//    Seeed Studio XIAO nRF52840 - board package "Seeed nRF52 Boards"
//                                (NOT the "mbed-enabled" one)
//
//  Other hardware:
//    Seeed ePaper Driver Board for XIAO + 1.54" 200x200 mono ePaper
//    GPS on D6/D7 (Seeed L76K for XIAO, or a GT-U7) - see README
//    3.7 V LiPo on the driver board's BAT connector; its switch = on/off
//
//  Libraries: Seeed GFX (Seeed_Arduino_LCD), TinyGPSPlus,
//             FlashStorage (SAMD21 only)
//
//  How it plays:
//    Power on -> screen shows your creature and level.
//    Walk into a grid square you've never visited -> level up.
//    Every 20 levels the creature grows. 500 levels = fully grown.
//    Tune the rules in config.h.
// =====================================================================

#include "config.h"
#include "TFT_eSPI.h"            // Seeed GFX library (pulls in driver.h)
#include <TinyGPSPlus.h>
#include <stdarg.h>
#include "game_logic.h"
#include "creature_art.h"

#ifndef EPAPER_ENABLE
#error "Seeed GFX is not set up for ePaper. Keep driver.h in the sketch folder and remove any other TFT_eSPI library."
#endif

// ---------------------------------------------------------------------
//  Debug printing (works the same on both boards)
// ---------------------------------------------------------------------
static void dbg(const char* fmt, ...) {
#if DEBUG_SERIAL
  char buf[160];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);
  Serial.print(buf);
#else
  (void)fmt;
#endif
}

// ---------------------------------------------------------------------
//  Globals
// ---------------------------------------------------------------------
EPaper      epaper;
TinyGPSPlus gps;
SquarefootGame  game;

#define GPS_SERIAL  Serial1        // XIAO D6 = TX, D7 = RX
#define GPS_BAUD    9600

static const uint32_t SAVE_MAGIC = 0x54465153;   // "SQFT"
static uint32_t gridMicroDeg() { return (uint32_t)(GRID_SIZE_DEG * 1000000.0 + 0.5); }

static bool     haveHadFix    = false;
static uint32_t lastProcessMs = 0;
static uint32_t lastLogMs     = 0;

// ---------------------------------------------------------------------
//  Saving progress (board-specific)
// ---------------------------------------------------------------------
#if defined(ARDUINO_ARCH_SAMD)
  #include "storage_samd.h"
#elif defined(ARDUINO_ARCH_NRF52)
  #include "storage_nrf52.h"
#elif defined(ARDUINO_ARCH_MBED)
  #error "For the XIAO nRF52840 pick the 'Seeed nRF52 Boards' package, not 'mbed-enabled'."
#else
  #error "Unsupported board. Use a Seeed XIAO SAMD21 or XIAO nRF52840."
#endif

// ---------------------------------------------------------------------
//  Screen (200 x 200)
//
//    +------------------------+
//    |                        |
//    |       creature         |  y 0..127
//    |       128x128          |
//    |------------------------|  ground line y 129
//    |         LV 123         |  big number
//    |   [#########-------]   |  progress to next growth
//    |   7 squares to grow    |  status line
//    +------------------------+
// ---------------------------------------------------------------------
static void drawScreen(const char* status) {
  epaper.fillScreen(TFT_WHITE);

  // creature
  uint8_t stage = game.stage();
  epaper.drawBitmap((200 - CREATURE_W) / 2, 0, CREATURE_STAGES[stage],
                    CREATURE_W, CREATURE_H, TFT_BLACK);
  epaper.drawFastHLine(16, 129, 168, TFT_BLACK);

  // level
  char buf[32];
  epaper.setTextColor(TFT_BLACK, TFT_WHITE);
  epaper.setTextDatum(MC_DATUM);
  snprintf(buf, sizeof(buf), "LV %u", game.level());
  epaper.drawString(buf, 100, 148, 4);

  // progress bar toward next growth stage
  const int bx = 30, by = 165, bw = 140, bh = 10;
  epaper.drawRect(bx, by, bw, bh, TFT_BLACK);
  int fillW = (bw - 4) * game.progressInStage() / LEVELS_PER_STAGE;
  if (fillW > 0) epaper.fillRect(bx + 2, by + 2, fillW, bh - 4, TFT_BLACK);

  // status line
  if (status) {
    snprintf(buf, sizeof(buf), "%s", status);
  } else if (game.isMaxLevel()) {
    snprintf(buf, sizeof(buf), "Fully grown!");
  } else if (game.level() > 0 && game.progressInStage() == 0) {
    snprintf(buf, sizeof(buf), "It grew!");
  } else {
    int left = LEVELS_PER_STAGE - game.progressInStage();
    snprintf(buf, sizeof(buf), "%d square%s to grow", left, left == 1 ? "" : "s");
  }
  epaper.drawString(buf, 100, 188, 2);

  epaper.update();   // full refresh (only happens on boot and level-ups)
  epaper.sleep();    // panel draws no power while sleeping; image stays
}

// ---------------------------------------------------------------------
//  GPS setup
// ---------------------------------------------------------------------
static void sendGpsCommand(const char* body) {   // body without $ and *checksum
  uint8_t cs = 0;
  for (const char* p = body; *p; p++) cs ^= (uint8_t)*p;
  char out[96];
  snprintf(out, sizeof(out), "$%s*%02X\r\n", body, cs);
  GPS_SERIAL.print(out);
}

static void setupGps() {
  GPS_SERIAL.begin(GPS_BAUD);
  delay(200);
  // Only send the two sentences we use (GGA = position/sats/HDOP,
  // RMC = position/speed). Less serial chatter for the CPU to wake for.
  sendGpsCommand("PCAS03,1,0,0,0,1,0,0,0,0,0,,,0,0");
}

static bool readFix(GpsFix& fix) {
  fix.valid      = gps.location.isValid() && gps.location.age() < 2000;
  fix.lat        = gps.location.lat();
  fix.lon        = gps.location.lng();
  fix.speedKmh   = gps.speed.isValid() ? (float)gps.speed.kmph() : 0.0f;
  fix.satellites = gps.satellites.isValid() ? (uint8_t)gps.satellites.value() : 0;
  fix.hdop       = gps.hdop.isValid() ? (float)gps.hdop.hdop() : 99.0f;
  return fix.valid;
}

// ---------------------------------------------------------------------
//  Setup / loop
// ---------------------------------------------------------------------
void setup() {
#if DEBUG_SERIAL
  Serial.begin(115200);
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 1500) delay(10);   // don't hang on battery
#endif
  dbg("\n=== Squarefoot ===\n");

  storageBegin();
#if RESET_PROGRESS_ON_BOOT
  dbg("RESET_PROGRESS_ON_BOOT is on - wiping save.\n");
  storageWipe();
#endif
#if !DEMO_MODE
  loadProgress(game);
#else
  dbg("DEMO MODE - progress will not be saved.\n");
#endif

  epaper.begin();
  drawScreen(DEMO_MODE ? "Demo mode" : "Looking for sky...");

#if !DEMO_MODE
  setupGps();
#endif
}

#if DEMO_MODE
void loop() {
  static uint32_t square = 0;
  delay(DEMO_SECONDS_PER_LEVEL * 1000UL);
  if (game.isMaxLevel()) return;
  // pretend we walked into the middle of the next square east
  GpsFix f = { true, 45.0 + GRID_SIZE_DEG / 2, -110.0 + GRID_SIZE_DEG * (square + 0.5),
               4.5f, 9, 0.9f };
  square++;
  for (int i = 0; i < CONFIRM_FIXES; i++) {
    if (game.processFix(f) == SquarefootGame::LEVEL_UP) {
      dbg("Demo level %u (stage %u)\n", game.level(), game.stage());
      drawScreen(nullptr);
    }
  }
}
#else
void loop() {
  while (GPS_SERIAL.available()) gps.encode(GPS_SERIAL.read());

  // Process roughly once per second, right after fresh GPS data arrives.
  if (gps.location.isUpdated() && millis() - lastProcessMs >= 900) {
    lastProcessMs = millis();
    GpsFix fix;
    readFix(fix);

    if (fix.valid && !haveHadFix) {
      haveHadFix = true;
      dbg("First fix: %ld, %ld (micro-degrees)\n", (long)(fix.lat * 1e6), (long)(fix.lon * 1e6));
      drawScreen(nullptr);            // clear the "Looking for sky" message
    }

    if (game.processFix(fix) == SquarefootGame::LEVEL_UP) {
      saveCell(game.newCellKey());
      dbg("LEVEL UP -> %u (stage %u)\n", game.level(), game.stage());
      drawScreen(nullptr);
    }

    if (millis() - lastLogMs > 5000) {
      lastLogMs = millis();
      // integers only: printf on this core may not support %f
      dbg("fix=%d lat=%ld lon=%ld (udeg) sats=%u hdop=%d.%d kmh=%d level=%u\n",
          fix.valid, (long)(fix.lat * 1e6), (long)(fix.lon * 1e6), fix.satellites,
          (int)fix.hdop, (int)(fix.hdop * 10) % 10, (int)fix.speedKmh, game.level());
    }
  }

  delay(20);   // lets the CPU sleep between serial bytes
}
#endif
