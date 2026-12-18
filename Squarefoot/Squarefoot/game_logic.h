// =====================================================================
//  Squarefoot - game logic
//  Plain C++ with no Arduino calls, so it can be unit-tested on a PC.
// =====================================================================
#pragma once
#include <stdint.h>
#include <math.h>
#include "config.h"

static_assert(GRID_SIZE_DEG >= 0.005, "GRID_SIZE_DEG must be 0.005 or larger");

// One reading from the GPS.
struct GpsFix {
  bool    valid;      // GPS reports a usable position
  double  lat;        // degrees
  double  lon;        // degrees
  float   speedKmh;
  uint8_t satellites;
  float   hdop;       // horizontal dilution of precision (lower = better)
};

// Turn a position into a single number that names its grid square.
inline uint32_t gridCellKey(double lat, double lon) {
  const double g = GRID_SIZE_DEG;
  const int32_t latCells = (int32_t)ceil(180.0 / g);
  const int32_t lonCells = (int32_t)ceil(360.0 / g);

  int32_t row = (int32_t)floor((lat + 90.0) / g);
  int32_t col = (int32_t)floor((lon + 180.0) / g);
  if (row < 0) row = 0;
  if (row >= latCells) row = latCells - 1;
  if (col < 0) col = 0;
  if (col >= lonCells) col = lonCells - 1;   // wraps the 180th meridian into one cell

  return (uint32_t)row * (uint32_t)lonCells + (uint32_t)col;
}

class SquarefootGame {
public:
  enum Event { NOTHING, LEVEL_UP };

  SquarefootGame() { reset(); }

  void reset() {
    count_ = 0;
    candidate_ = 0;
    candidateHits_ = 0;
    secondsSinceFast_ = DRIVE_COOLDOWN_SEC;   // allow levelling right after power-on
  }

  // Load a square that was saved earlier (used at power-on).
  // Returns false if it was a duplicate or the list is full.
  bool restoreCell(uint32_t key) {
    if (count_ >= MAX_LEVEL || isVisited(key)) return false;
    visited_[count_++] = key;
    return true;
  }

  // Feed one GPS reading (call about once per second).
  // On LEVEL_UP, newCellKey() is the square to save.
  Event processFix(const GpsFix& fix) {
    if (!fix.valid || fix.satellites < MIN_SATELLITES || fix.hdop > MAX_HDOP) {
      candidateHits_ = 0;              // bad fix breaks the "in a row" streak
      return NOTHING;
    }

    if (fix.speedKmh > MAX_SPEED_KMH) {
      secondsSinceFast_ = 0;
      candidateHits_ = 0;
      return NOTHING;
    }
    if (secondsSinceFast_ < DRIVE_COOLDOWN_SEC) {
      secondsSinceFast_++;
      candidateHits_ = 0;
      return NOTHING;
    }

    if (count_ >= MAX_LEVEL) return NOTHING;   // game complete

    uint32_t key = gridCellKey(fix.lat, fix.lon);
    if (isVisited(key) || nearCellEdge(fix.lat, fix.lon)) {
      candidateHits_ = 0;
      return NOTHING;
    }

    if (candidateHits_ > 0 && key == candidate_) {
      candidateHits_++;
    } else {
      candidate_ = key;
      candidateHits_ = 1;
    }

    if (candidateHits_ >= CONFIRM_FIXES) {
      visited_[count_++] = key;
      candidateHits_ = 0;
      lastNew_ = key;
      return LEVEL_UP;
    }
    return NOTHING;
  }

  uint16_t level() const { return count_; }
  bool     isMaxLevel() const { return count_ >= MAX_LEVEL; }
  uint32_t newCellKey() const { return lastNew_; }

  // Growth stage 0..STAGE_COUNT-1
  uint8_t stage() const { return stageForLevel(count_); }

  static uint8_t stageForLevel(uint16_t level) {
    uint16_t s = level / LEVELS_PER_STAGE;
    return s >= STAGE_COUNT ? STAGE_COUNT - 1 : (uint8_t)s;
  }

  // Levels gained toward the next growth stage (0..LEVELS_PER_STAGE-1)
  uint8_t progressInStage() const {
    if (isMaxLevel()) return LEVELS_PER_STAGE;
    return count_ % LEVELS_PER_STAGE;
  }

private:
  static bool nearCellEdge(double lat, double lon) {
    const double g = GRID_SIZE_DEG;
    double y = (lat + 90.0) / g;  y -= floor(y);   // 0..1 position inside the square
    double x = (lon + 180.0) / g; x -= floor(x);
    const double m = EDGE_MARGIN_DEG / g;
    return y < m || y > 1.0 - m || x < m || x > 1.0 - m;
  }

  bool isVisited(uint32_t key) const {
    for (uint16_t i = 0; i < count_; i++)
      if (visited_[i] == key) return true;
    return false;
  }

  uint32_t visited_[MAX_LEVEL];
  uint16_t count_;
  uint32_t candidate_;
  uint8_t  candidateHits_;
  uint32_t lastNew_ = 0;
  uint16_t secondsSinceFast_;
};
