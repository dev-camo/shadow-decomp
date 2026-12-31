/* EggMecaModeCtrlUnit (class name from RTTI): the control unit of the Egg Mecha bosses that runs
 * their current mode through the mode units of EggMecaModeCtrlUnit.h. BossModeCtrlUnit::Update
 * passes CreateUnit BossVarParam::m_mode, which it fills from the mode requested in m_nextMode
 * (see BossVarParam). File name inferred from the class. The linker keeps this file's copies of
 * the mode units' inline methods and vtables. The methods below are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Boss/EggMeca/EggMecaModeCtrlUnit.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/EggMeca/EggMecaCtrlUnit.h"
#include "Game/Boss/EggMeca/EggMecaVarParam.h"

BossCtrlUnit *EggMecaModeCtrlUnit::CreateUnit(int mode) {
    switch (mode) {
    /* MODE_WAIT and 7 have no unit of their own beyond default: like MODE_NONE and any mode
     * outside 0-16 they create WAIT through default. */
    case MODE_NONE:
    case MODE_WAIT:
    case 7:
    default:
        return new EggMecaModeCtrlUnit_WAIT(m_eggMecaParam);
    case MODE_EDIT:
        return new EggMecaModeCtrlUnit_EDIT(m_eggMecaParam);
    case MODE_GET_COMBO:
        return new EggMecaModeCtrlUnit_GET_COMBO(m_eggMecaParam);
    case MODE_GET_ATK:
        return new EggMecaModeCtrlUnit_GET_ATK(m_eggMecaParam);
    case MODE_MOVE:
        return new EggMecaModeCtrlUnit_MOVE(m_eggMecaParam);
    case MODE_DASH:
        return new EggMecaModeCtrlUnit_DASH(m_eggMecaParam);
    case MODE_ATK_HAMMER:
        return new EggMecaModeCtrlUnit_ATK_HAMMER(m_eggMecaParam);
    case MODE_ATK_SHOOT:
        return new EggMecaModeCtrlUnit_ATK_SHOOT(m_eggMecaParam);
    case MODE_ATK_MOVE:
        return new EggMecaModeCtrlUnit_ATK_MOVE(m_eggMecaParam);
    case MODE_ATK_BOMB:
        return new EggMecaModeCtrlUnit_ATK_BOMB(m_eggMecaParam);
    case MODE_ATK_LASER:
        return new EggMecaModeCtrlUnit_ATK_LASER(m_eggMecaParam);
    case MODE_ATK_JUMP:
        return new EggMecaModeCtrlUnit_ATK_JUMP(m_eggMecaParam);
    case MODE_START:
        return new EggMecaModeCtrlUnit_START(m_eggMecaParam);
    case MODE_BELOW_HALF:
        return new EggMecaModeCtrlUnit_BELOW_HALF(m_eggMecaParam);
    case MODE_DEATH:
        return new EggMecaModeCtrlUnit_DEATH(m_eggMecaParam);
    }
}

EggMecaModeCtrlUnit::~EggMecaModeCtrlUnit() {}

bool EggMecaModeCtrlUnit::Update(float arg) {
    return BossModeCtrlUnit::Update(arg);
}
