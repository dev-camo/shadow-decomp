#ifndef GAME_TGAMEINFOMATION_H
#define GAME_TGAMEINFOMATION_H

#include "Game/Task.h"
#include "layout_check.h"

/* TGameInfomation (class name from RTTI, with Task as its only base): parent task for the in-game
 * HUD tasks. Its constructor (0x800C0488) loads "number.txd" into lbl_805EE68C if not already
 * loaded, creates the HUD child tasks unless g_gameState.currentStage.isEvent (0xB4) is set,
 * and stores the TGiPause child in g_giPause. Its destructor (0x800C040C) tears down mission and
 * enemy gauge state and releases lbl_805EE68C. */
class TGameInfomation : public Task {
  public:
    /* Constructs the in-game HUD task under parent and spawns its child tasks. */
    explicit TGameInfomation(Task *parent);
    virtual ~TGameInfomation();
};
CHECK_SIZEOF(TGameInfomation, 0x28);

struct RwTexDictionary;

extern "C" {
/* The "number.txd" texture dictionary that TGameInfomation's constructor loads and its destructor
 * releases (USA 0x805EE68C); null while no TGameInfomation exists. */
extern RwTexDictionary *lbl_805EE68C;
/* Defined in TGameInfomation.cpp (purpose unknown); ResultTask uses it as the index of the style
 * of its lines (0 or 1). */
extern u32 g_gameInfomationUnk_805EE690;
/* Formats name, the language suffix ("_JP", "_EN", ...) that g_gameState.languageSettings.language
 * selects and ".txd" into a 0x40-byte static buffer, replaces the buffer's contents with the copy
 * that RsPathnameCreate makes of them and returns the buffer (behaviour inferred from its body;
 * requires non-null name, one of the six languages in g_gameState, non-null result from
 * RsPathnameCreate, the complete formatted path including its NUL terminator under 0x40 bytes --
 * with the 3-byte language suffix and 4-byte ".txd" extension, name can be at most 56 bytes -- and
 * the normalized copy returned by RsPathnameCreate including NUL under 0x40 bytes; subsequent calls
 * overwrite the returned static buffer). */
const char *fn_800C02CC(const char *name);
/* Marks the active TGiPause task (g_giPause) finished (m_flags |= 1), clears g_giPause, and
 * returns true; returns false when g_giPause is null (behaviour inferred). */
bool fn_800C0358(void);
/* Marks the active TGameInfomation task (g_gameInfomation) finished (m_flags |= 1) and clears
 * g_gameInfomation when non-null (behaviour inferred). */
void fn_800C0388(void);
/* Creates the singleton TGameInfomation task under task root 3 and stores it in g_gameInfomation
 * when g_gameInfomation is null (behaviour inferred). */
void fn_800C03AC(void);
}

#endif
