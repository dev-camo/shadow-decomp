#ifndef GAME_GAMEINFO_GAMEINFOMATION_H
#define GAME_GAMEINFO_GAMEINFOMATION_H

#include "Game/System/Task.h"
#include "layout_check.h"

/* TGameInfomation (class name from RTTI, with Task as its only base): parent task for the in-game
 * HUD tasks. Unless g_gameState.currentStage.isEvent is set, its constructor (USA (GUPE8P)
 * 0x800C0488) loads "number.txd" into g_numberTexDictionary if not already loaded, creates the HUD
 * child tasks and remembers the TGiPause among them. Its destructor (0x800C040C) tears down mission
 * and enemy gauge state and releases g_numberTexDictionary. The names of the static functions are
 * inferred, and so is that they are members: they take no object. */
class TGameInfomation : public Task {
  public:
    /* Constructs the in-game HUD task under parent and spawns its child tasks. */
    explicit TGameInfomation(Task *parent);
    virtual ~TGameInfomation();

    /* Creates the task under the Scene root unless there is one. */
    static void Create();
    /* Finishes the task that Create made and forgets it, when there is one. */
    static void Close();
    /* Finishes the pause screen's task and forgets it. Returns false when there is none. */
    static bool ClosePause();
};
CHECK_SIZEOF(TGameInfomation, 0x28);

struct RwTexDictionary;

/* The "number.txd" texture dictionary that TGameInfomation's constructor loads and its destructor
 * releases (name inferred); null while no TGameInfomation exists. */
extern RwTexDictionary *g_numberTexDictionary;

/* ResultTask uses this index to select one of two layouts per line. The USA GameCube release
 * (GUPE8P) reads a word at 0x80202BDC. The USA PS2 release (SLUS_212.61) reads a byte at
 * 0x4BF8D4. The enum and its names are inferred. Both layouts are the same for every line.
 * Nothing writes the index here, on PS2 (0x9C0098) or on the North American Xbox (0x55956C). */
enum ResultLayoutIndex { RESULT_LAYOUT_FIRST, RESULT_LAYOUT_SECOND };
CHECK_SIZEOF_GC(ResultLayoutIndex, 4);
CHECK_SIZEOF_PS2(ResultLayoutIndex, 1);

extern ResultLayoutIndex g_resultLayoutIndex;

/* Returns the file name of a texture dictionary for the text language (name inferred): name, the
 * suffix ("_JP", "_EN", ...) that g_gameState.languageSettings.language selects and ".txd",
 * normalized by RsPathnameCreate. The result stands in a static buffer of 0x40 bytes, which the
 * next call overwrites. Both the text and its normalized copy have to fit into it with their NUL:
 * name can be at most 56 bytes, as the suffix has 3 and the extension 4. name, the language and the
 * result of RsPathnameCreate are used without a check. */
const char *GetLocalizedTxdFileName(const char *name);

#endif
