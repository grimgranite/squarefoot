// =====================================================================
//  Saving progress - XIAO SAMD21 version
//
//  The SAMD21 has no file system, so all visited squares live in one block
//  of program flash (FlashStorage library). Each level-up rewrites the block.
//
//  NOTE: uploading a new sketch erases this block, so your creature
//  starts over at level 0 after every firmware update.
// =====================================================================
#pragma once
#include <FlashStorage.h>

struct SaveBlob {
  uint32_t magic;
  uint32_t gridMicroDeg;     // grid size the save was made with
  uint16_t count;
  uint16_t pad;
  uint32_t keys[MAX_LEVEL];
};

Flash(saveFlash, sizeof(SaveBlob));
static SaveBlob saveBlob;    // kept in RAM (2 KB) so saving doesn't need the stack

static void storageBegin() {}

__attribute__((unused)) static void storageWipe() {
  memset(&saveBlob, 0, sizeof(saveBlob));
  saveFlash.erase();
}

static void loadProgress(SquarefootGame& game) {
  saveFlash.read(&saveBlob);

  if (saveBlob.magic != SAVE_MAGIC) {
    dbg("No save yet - starting a new creature.\n");
    memset(&saveBlob, 0, sizeof(saveBlob));
    saveBlob.magic = SAVE_MAGIC;
    saveBlob.gridMicroDeg = gridMicroDeg();
    return;   // nothing to write until the first level-up
  }
  if (saveBlob.gridMicroDeg != gridMicroDeg()) {
    dbg("Grid size changed - starting fresh.\n");
    memset(&saveBlob, 0, sizeof(saveBlob));
    saveBlob.magic = SAVE_MAGIC;
    saveBlob.gridMicroDeg = gridMicroDeg();
    return;
  }

  if (saveBlob.count > MAX_LEVEL) saveBlob.count = MAX_LEVEL;
  for (uint16_t i = 0; i < saveBlob.count; i++) game.restoreCell(saveBlob.keys[i]);
  dbg("Loaded save: level %u\n", game.level());
}

static void saveCell(uint32_t key) {
  if (saveBlob.count >= MAX_LEVEL) return;
  saveBlob.magic = SAVE_MAGIC;
  saveBlob.gridMicroDeg = gridMicroDeg();
  saveBlob.keys[saveBlob.count++] = key;
  saveFlash.erase();
  saveFlash.write(&saveBlob);
}
