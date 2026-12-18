// Host-side test for game_logic.h. Build and run:
//   g++ -std=c++17 -I../Squarefoot test_game_logic.cpp -o test && ./test
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <random>
#include "game_logic.h"

static int failures = 0;
#define CHECK(cond, msg) do { if (!(cond)) { printf("FAIL: %s\n", msg); failures++; } \
                              else printf("ok:   %s\n", msg); } while (0)

static GpsFix fix(double lat, double lon, float kmh = 4.5f) {
  return GpsFix{true, lat, lon, kmh, 8, 1.0f};
}

// Walk in a straight line, one fix per second. Returns levels gained.
static int walk(SquarefootGame& g, double& lat, double& lon, double dLatPerSec,
                double dLonPerSec, int seconds, float kmh) {
  int ups = 0;
  for (int i = 0; i < seconds; i++) {
    lat += dLatPerSec; lon += dLonPerSec;
    if (g.processFix(fix(lat, lon, kmh)) == SquarefootGame::LEVEL_UP) ups++;
  }
  return ups;
}

int main() {
  // 5 km/h walking ~= 1.39 m/s ~= 0.0000125 deg latitude per second
  const double WALK = 0.0000125;

  // 1. Power on and stand still: first square counts after CONFIRM_FIXES.
  {
    SquarefootGame g;
    double lat = 45.0389, lon = -110.9065;   // arbitrary test point (not a real location of note)
    int ups = walk(g, lat, lon, 0, 0, 60, 0);
    CHECK(ups == 1 && g.level() == 1, "starting square counts once");
  }

  // 2. Walk 5 km north: should cross ~4-5 squares of 0.01 deg (~1.1 km).
  {
    SquarefootGame g;
    double lat = 45.0389, lon = -110.9065;
    int ups = walk(g, lat, lon, WALK, 0, 3600, 4.5f);
    printf("      walked 1 h north -> level %d\n", g.level());
    CHECK(ups >= 4 && ups <= 6, "1 hour walk gives 4-6 levels");

    // Walk back south over the same ground: no new levels.
    ups = walk(g, lat, lon, -WALK, 0, 3600, 4.5f);
    CHECK(ups == 0, "retracing visited squares gives nothing");
  }

  // 3. GPS jitter while standing on a grid line.
  {
    SquarefootGame g;
    std::mt19937 rng(42);
    std::normal_distribution<double> noise(0.0, 0.00002);   // ~2 m
    int ups = 0;
    for (int i = 0; i < 3600; i++) {
      double lat = 45.0400 + noise(rng);   // exactly on a 0.01 line
      double lon = -110.9100 + noise(rng);  // and on a column line
      if (g.processFix(fix(lat, lon, 0.3f)) == SquarefootGame::LEVEL_UP) ups++;
    }
    printf("      jitter on a corner for 1 h -> level %d\n", g.level());
    CHECK(g.level() == 0, "jitter on a grid corner farms nothing");
    double lat = 45.0400 + 0.0004, lon = -110.9100 + 0.0004;   // step ~45 m in
    walk(g, lat, lon, 0, 0, 10, 0.5f);
    CHECK(g.level() == 1, "stepping well inside the square counts it");
  }

  // 4. Driving does not count, even when stopping at a light.
  {
    SquarefootGame g;
    double lat = 45.0389, lon = -110.9065;
    walk(g, lat, lon, 0, 0, 10, 0);                       // level 1 at start
    int ups = 0;
    for (int leg = 0; leg < 10; leg++) {
      ups += walk(g, lat, lon, 0.00015, 0, 120, 55.0f);   // drive 2 min
      ups += walk(g, lat, lon, 0, 0, 45, 0.0f);           // red light 45 s
    }
    CHECK(ups == 0, "driving with stops earns nothing");
    ups = walk(g, lat, lon, 0, 0, 200, 0.0f);             // park and get out
    CHECK(ups == 1, "after parking cooldown, new square counts");
  }

  // 5. Bad fixes are ignored.
  {
    SquarefootGame g;
    GpsFix f = fix(45.0389, -110.9065);
    f.satellites = 2;
    for (int i = 0; i < 30; i++) g.processFix(f);
    CHECK(g.level() == 0, "low satellite count ignored");
    f.satellites = 8; f.hdop = 9.0f;
    for (int i = 0; i < 30; i++) g.processFix(f);
    CHECK(g.level() == 0, "high HDOP ignored");
    f.valid = false; f.hdop = 1.0f;
    for (int i = 0; i < 30; i++) g.processFix(f);
    CHECK(g.level() == 0, "invalid fix ignored");
  }

  // 6. Stages, cap at 500, restore from save.
  {
    SquarefootGame g;
    CHECK(SquarefootGame::stageForLevel(0) == 0, "level 0 = stage 0");
    CHECK(SquarefootGame::stageForLevel(19) == 0, "level 19 = stage 0");
    CHECK(SquarefootGame::stageForLevel(20) == 1, "level 20 = stage 1");
    CHECK(SquarefootGame::stageForLevel(499) == 24, "level 499 = stage 24");
    CHECK(SquarefootGame::stageForLevel(500) == 24, "level 500 = stage 24 (final)");

    for (uint32_t k = 0; k < 600; k++) g.restoreCell(k * 7);
    CHECK(g.level() == 500 && g.isMaxLevel(), "caps at 500");
    CHECK(!g.restoreCell(3), "can't restore past cap");
    GpsFix f = fix(-33.9, 151.2);   // somewhere brand new
    int ups = 0;
    for (int i = 0; i < 30; i++) ups += g.processFix(f) == SquarefootGame::LEVEL_UP;
    CHECK(ups == 0, "no levels after 500");

    SquarefootGame h;
    h.restoreCell(gridCellKey(45.0389, -110.9065));
    CHECK(!h.restoreCell(gridCellKey(45.0389, -110.9065)), "duplicate restore rejected");
    for (int i = 0; i < 30; i++) h.processFix(fix(45.0389, -110.9065));
    CHECK(h.level() == 1, "restored square isn't counted twice");
  }

  // 7. Grid keys: neighbours differ, same square matches, extremes don't crash.
  {
    CHECK(gridCellKey(45.0351, -110.9049) == gridCellKey(45.0399, -110.9001), "same square same key");
    CHECK(gridCellKey(45.0399, -110.9001) != gridCellKey(45.0401, -110.9001), "north neighbour differs");
    CHECK(gridCellKey(45.0399, -110.9001) != gridCellKey(45.0399, -110.8999), "east neighbour differs");
    CHECK(gridCellKey(-33.85, 151.21) != gridCellKey(33.85, -151.21), "hemispheres differ");
    gridCellKey(90.0, 180.0); gridCellKey(-90.0, -180.0);
    CHECK(true, "poles and date line don't crash");
  }

  printf("\n%s (%d failure%s)\n", failures ? "TESTS FAILED" : "ALL TESTS PASSED",
         failures, failures == 1 ? "" : "s");
  return failures ? 1 : 0;
}
