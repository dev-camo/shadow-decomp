#ifndef GAME_BOSS_BLACKDOOM_BLACKDOOMMODECTRLUNIT_H
#define GAME_BOSS_BLACKDOOM_BLACKDOOMMODECTRLUNIT_H

#include "Game/Boss/BlackDoom/BlackDoomCtrlUnit.h"
#include "Game/Boss/BlackDoom/BlackDoomVarParam.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "layout_check.h"

/* BlackDoomModeCtrlUnit (class name and bases from RTTI): the mode unit of the BLACK_DOOM boss.
 * The constructor is inline; the linker keeps the copy in the BLACK_DOOM unit (0x80283468). The
 * other methods are defined in the boss's mode-unit file, which starts at 0x802839E4: Update
 * (0x802839E4) calls BossModeCtrlUnit::Update, and CreateUnit (0x80283AB0) creates the unit of
 * one of thirteen modes. */
class BlackDoomModeCtrlUnit : public BlackDoomCtrlUnit, public BossModeCtrlUnit {
  public:
    BlackDoomModeCtrlUnit(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param), BossModeCtrlUnit(param) {}
    virtual ~BlackDoomModeCtrlUnit();
    virtual bool Update(float arg);
    virtual BossCtrlUnit *CreateUnit(int mode);
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit, 0x28);

#endif
