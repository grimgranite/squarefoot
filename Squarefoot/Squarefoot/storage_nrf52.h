// =====================================================================
//  Saving progress - XIAO nRF52840 version
//
//  Uses the board's built-in flash file system. Each new square is appended
//  to /squarefoot.bin. Progress survives firmware updates.
// =====================================================================
#pragma once
#include <Adafruit_LittleFS.h>
#include <InternalFileSystem.h>

using namespace Adafruit_LittleFS_Namespace;

static const char* SAVE_PATH = "/squarefoot.bin";
static const char* OLD_PATH  = "/squarefoot_old.bin";

struct SaveHeader {
  uint32_t magic;
  uint32_t gridMicroDeg;     // grid size the save was made with
};

static void storageBegin() { InternalFS.begin(); }

static void writeFreshSave() {
  InternalFS.remove(SAVE_PATH);
  File f(InternalFS);
  if (f.open(SAVE_PATH, FILE_O_WRITE)) {
    SaveHeader h = { SAVE_MAGIC, gridMicroDeg() };
    f.write((const uint8_t*)&h, sizeof(h));
    f.close();
  }
}

__attribute__((unused)) static void storageWipe() { InternalFS.remove(SAVE_PATH); }

static void loadProgress(SquarefootGame& game) {
  File f(InternalFS);
  if (!f.open(SAVE_PATH, FILE_O_READ)) {
    dbg("No save file yet - starting a new creature.\n");
    writeFreshSave();
    return;
  }

  SaveHeader h;
  bool ok = f.read((uint8_t*)&h, sizeof(h)) == sizeof(h) && h.magic == SAVE_MAGIC;
  if (ok && h.gridMicroDeg != gridMicroDeg()) {
    // Grid size changed in config.h: old squares don't line up with new ones.
    dbg("Grid size changed. Old save kept as %s, starting fresh.\n", OLD_PATH);
    f.close();
    InternalFS.remove(OLD_PATH);
    InternalFS.rename(SAVE_PATH, OLD_PATH);
    writeFreshSave();
    return;
  }
  if (!ok) {
    dbg("Save file unreadable - starting fresh.\n");
    f.close();
    writeFreshSave();
    return;
  }

  uint32_t key;
  while (f.read((uint8_t*)&key, sizeof(key)) == sizeof(key)) game.restoreCell(key);
  f.close();
  dbg("Loaded save: level %u\n", game.level());
}

static void saveCell(uint32_t key) {
  File f(InternalFS);
  if (f.open(SAVE_PATH, FILE_O_WRITE)) {
    f.seek(f.size());      // append
    f.write((const uint8_t*)&key, sizeof(key));
    f.close();
  } else {
    dbg("ERROR: could not save square!\n");
  }
}
