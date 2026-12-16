/* EggMecaModeCtrlUnit (class name from RTTI): the control unit of the Egg Mecha bosses that runs
 * their current mode through the mode units of EggMecaModeCtrlUnit.h. BossModeCtrlUnit::Update
 * passes CreateUnit BossVarParam::field_0xC, which it fills from the mode requested in field_0x14
 * (see BossVarParam). File name inferred from the class. The linker keeps this file's copies of
 * the mode units' inline methods and vtables. The methods below are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/EggMecaModeCtrlUnit.h"
#include "Game/BossCtrlUnit.h"
#include "Game/EggMecaCtrlUnit.h"
#include "Game/EggMecaVarParam.h"

BossCtrlUnit *EggMecaModeCtrlUnit::CreateUnit(int mode) {
    switch (mode) {
    /* Modes 2 and 7 have no unit of their own: like 0 and any mode outside 0-16 they create WAIT
     * through default. */
    case 0:
    case 2:
    case 7:
    default:
        return new EggMecaModeCtrlUnit_WAIT(m_eggMecaParam);
    case 1:
        return new EggMecaModeCtrlUnit_EDIT(m_eggMecaParam);
    case 3:
        return new EggMecaModeCtrlUnit_GET_COMBO(m_eggMecaParam);
    case 4:
        return new EggMecaModeCtrlUnit_GET_ATK(m_eggMecaParam);
    case 5:
        return new EggMecaModeCtrlUnit_MOVE(m_eggMecaParam);
    case 6:
        return new EggMecaModeCtrlUnit_DASH(m_eggMecaParam);
    case 8:
        return new EggMecaModeCtrlUnit_ATK_HAMMER(m_eggMecaParam);
    case 9:
        return new EggMecaModeCtrlUnit_ATK_SHOOT(m_eggMecaParam);
    case 10:
        return new EggMecaModeCtrlUnit_ATK_MOVE(m_eggMecaParam);
    case 11:
        return new EggMecaModeCtrlUnit_ATK_BOMB(m_eggMecaParam);
    case 12:
        return new EggMecaModeCtrlUnit_ATK_LASER(m_eggMecaParam);
    case 13:
        return new EggMecaModeCtrlUnit_ATK_JUMP(m_eggMecaParam);
    case 14:
        return new EggMecaModeCtrlUnit_START(m_eggMecaParam);
    case 15:
        return new EggMecaModeCtrlUnit_BELOW_HALF(m_eggMecaParam);
    case 16:
        return new EggMecaModeCtrlUnit_DEATH(m_eggMecaParam);
    }
}

EggMecaModeCtrlUnit::~EggMecaModeCtrlUnit() {}

bool EggMecaModeCtrlUnit::Update(float arg) {
    return BossModeCtrlUnit::Update(arg);
}
