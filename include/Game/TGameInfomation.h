#ifndef GAME_TGAMEINFOMATION_H
#define GAME_TGAMEINFOMATION_H

#include "Game/Task.h"
#include "layout_check.h"

/* TGameInfomation (class name from RTTI, with Task as its only base): parent task for the in-game
 * HUD tasks. Its constructor (0x800C0488) loads "number.txd" into lbl_805EE68C if not already
 * loaded, creates the HUD child tasks unless lbl_8057D6A0.field_0xA8.field_0xB[1] (0xB4) is set,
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
/* Formats name, the language suffix ("_JP", "_EN", ...) that lbl_8057D6A0.field_0x58.field_0x0
 * selects and ".txd" into a 0x40-byte static buffer, replaces the buffer's contents with the copy
 * that fn_80051810 makes of them and returns the buffer (behaviour inferred from its body;
 * requires non-null name, lbl_8057D6A0.field_0x58.field_0x0 in [0, 5], non-null result from
 * fn_80051810, the complete formatted path including its NUL terminator under 0x40 bytes -- with
 * the 3-byte language suffix and 4-byte ".txd" extension, name can be at most 56 bytes -- and the
 * normalized copy returned by fn_80051810 including NUL under 0x40 bytes; subsequent calls
 * overwrite the returned static buffer). */
const char *fn_800C02CC(const char *name);
/* Marks the active TGiPause task (g_giPause) finished (m_flags |= 1), clears g_giPause, and
 * returns true; returns false when g_giPause is null (behaviour inferred). */
bool fn_800C0358(void);
/* Marks the active TGameInfomation task (g_gameInfomation) finished (m_flags |= 1) and clears
 * g_gameInfomation when non-null (behaviour inferred). */
void fn_800C0388(void);
/* Creates the singleton TGameInfomation task under task layer 3 and stores it in g_gameInfomation
 * when g_gameInfomation is null (behaviour inferred). */
void fn_800C03AC(void);
}

#endif
