#ifndef GAME_UNKMANAGER_80117578_H
#define GAME_UNKMANAGER_80117578_H

#include "Game/Task.h"
#include "layout_check.h"

/* The object that the singleton accessor Sonicteam::System::Singleton<UnkManager_80117578, ...>::
 * Instance (USA (GUPE8P) 0x80117578, kept in Game/SavePoint.cpp with its creating function at
 * 0x801175AC and called from other units) returns (placeholder name after that address; the
 * original class is unknown). Only the task pointer at 0x0 is known: fn_8020261C reads it. */
class UnkManager_80117578 {
  public:
    UnkManager_80117578() : field_0x0(0) {}

    /* 0x0 */ Task *field_0x0;
};
CHECK_SIZEOF(UnkManager_80117578, 0x4);

extern "C" {
/* Releases/closes the ResultTask held by manager (USA 0x80177FA4; requires manager non-null). */
void fn_80177FA4(UnkManager_80117578 *manager);
/* Returns true when the task at 0x0 is null or is not a ResultTask (class name from RTTI);
 * otherwise whether the ResultTask's word at 0xA0 is 5 or 7 (behaviour from its body; the result
 * type is inferred). */
bool fn_8020261C(UnkManager_80117578 *manager);
/* Closes the manager's task (fn_80177FA4) and stores a new ResultTask of type mode, under
 * RenderLevelManager::Instance()->GetLevel(RenderLevel_Sprite), in it; returns true (USA
 * 0x80202688; requires manager non-null; the result type is inferred from the constant). */
bool fn_80202688(UnkManager_80117578 *manager, int mode);
}

#endif
