// =====================================================================
//  Squarefoot - game settings
//  Everything you might want to tune lives in this file.
// =====================================================================
#pragma once

// ---------- Game rules ----------------------------------------------

// Size of one grid square, in degrees of latitude/longitude.
//   0.01  = about 1.1 km tall (x ~0.8 km wide at 45 deg latitude)  <- default
//   0.005 = about 550 m tall (levels come twice as fast)
//   0.02  = about 2.2 km tall (a real slow burn)
// Must be 0.005 or larger (keeps grid IDs inside 32 bits).
#define GRID_SIZE_DEG        0.01

#define MAX_LEVEL            500   // one level per new grid square
#define LEVELS_PER_STAGE     20    // creature grows every 20 levels
#define STAGE_COUNT          25    // 500 / 20 = 25 growth stages

// ---------- GPS quality / anti-cheat --------------------------------

// A new square only counts after this many good fixes in a row inside it
// (GPS updates once per second). Stops GPS jitter on a grid line from
// awarding levels while you stand still.
#define CONFIRM_FIXES        5

// A new square only counts once you are this far inside it (degrees,
// 0.0002 = about 20 m). Stops someone standing on a grid corner from
// collecting all four neighbouring squares off GPS wobble.
#define EDGE_MARGIN_DEG      0.0002

// Faster than this = probably not walking. km/h.
#define MAX_SPEED_KMH        10.0

// After going faster than MAX_SPEED_KMH, no levels for this many seconds.
// Stops a car that pauses at a stop light from earning a level.
#define DRIVE_COOLDOWN_SEC   120

// Ignore fixes worse than this.
#define MIN_SATELLITES       4
#define MAX_HDOP             3.0

// ---------- Testing switches (leave all at 0 for real use) ----------

// 1 = fake a walk on the desk so you can watch the creature grow without
//     going outside. Progress made in demo mode is NOT saved.
#define DEMO_MODE            0
// How many seconds between fake grid squares in demo mode.
#define DEMO_SECONDS_PER_LEVEL 4

// 1 = wipe all saved progress at power-on. Flash once with this set to 1,
//     power cycle, then set back to 0 and flash again.
#define RESET_PROGRESS_ON_BOOT 0

// 1 = print GPS and game info over USB serial (115200 baud).
#define DEBUG_SERIAL         1
