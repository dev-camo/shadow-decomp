#ifndef GAME_GAMEINFO_TGAMEINFOMATION_H
#define GAME_GAMEINFO_TGAMEINFOMATION_H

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
/* Which of its lines' two layouts ResultTask uses (name inferred). Nothing writes it here, in the
 * PS2 release (SLUS-21261, 0x9C0098) or in the North American Xbox release (0x55956C), and the two
 * layouts of every line are the same. It is a word in the GameCube releases and a single byte in
 * the PS2 release (0x4BF8D4), so an enumeration in the original, whose values are unknown. */
extern u32 g_resultLayoutIndex;
/* Returns the file name of a texture dictionary for the text language (name inferred): name, the
 * suffix ("_JP", "_EN", ...) that g_gameState.languageSettings.language selects and ".txd",
 * normalized by RsPathnameCreate. The result stands in a static buffer of 0x40 bytes, which the
 * next call overwrites. Both the text and its normalized copy have to fit into it with their NUL:
 * name can be at most 56 bytes, as the suffix has 3 and the extension 4. name, the language and the
 * result of RsPathnameCreate are used without a check. */
const char *GetLocalizedTxdFileName(const char *name);

#endif
