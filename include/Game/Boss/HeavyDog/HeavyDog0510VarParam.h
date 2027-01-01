#ifndef GAME_BOSS_HEAVYDOG_HEAVYDOG0510VARPARAM_H
#define GAME_BOSS_HEAVYDOG_HEAVYDOG0510VARPARAM_H

#include "Game/Boss/HeavyDog/HeavyDogVarParam.h"
#include <dolphin/types.h>
#include "layout_check.h"

class HeavyDog0510;

/* HeavyDog0510VarParam (class name from RTTI; bases HeavyDogVarParam and BossVarParam): the
 * variables of the HEAVY_DOG_0510 boss. Member names are inferred from HeavyDog0510,
 * HeavyDog0510CtrlUnit, and HeavyDog0510ModeCtrlUnit. The constructor leaves m_homeOrbitRadius and
 * m_orbitRadius uninitialised; HeavyDog0510::Init sets m_homeOrbitRadius and m_bossTask. The
 * constructor and destructor are inline; the copies the linker keeps are those of the
 * HEAVY_DOG_0510 unit (0x80254198, 0x802539B8), which call HeavyDogVarParam's in the HEAVY_DOG_0410
 * unit. */
struct HeavyDog0510VarParam : public HeavyDogVarParam {
    HeavyDog0510VarParam() {
        m_orbitRadiusSpeed = 100.0f;
        m_bombFuseTime = 10.0f;
        m_bombInterval = 5.0f;
        m_bombBatchCount = 3;
        m_bombSpeed = 400.0f;
        m_bombSpread = 400.0f;
        m_cameraDisableHeight = 20.0f;
        m_orbitAngularSpeed = 0.0f;
        m_bossTask = 0;
    }
    virtual ~HeavyDog0510VarParam() {}

    /* Speed at which m_orbitRadius approaches m_homeOrbitRadius in 0510 Move (units/sec). */
    /* 0x1D8 */ float m_orbitRadiusSpeed;
    /* Fuse time (seconds) passed to ThrowBomb::Launch in HeavyDog0510CtrlUnit_Bomb. */
    /* 0x1DC */ float m_bombFuseTime;
    /* Seconds between bomb volleys and number of bombs per volley in 0510 CHASE and ESCAPE. */
    /* 0x1E0 */ float m_bombInterval;
    /* 0x1E4 */ s32 m_bombBatchCount;
    /* Base horizontal throw speed toward the origin and the largest random horizontal speed added
     * to a thrown bomb's velocity. */
    /* 0x1E8 */ float m_bombSpeed;
    /* 0x1EC */ float m_bombSpread;
    /* Boss height above which 0510 FixLookCharCamera disables itself while m_playerPosition.y is
     * below -52. */
    /* 0x1F0 */ float m_cameraDisableHeight;
    /* Horizontal distance of m_homePosition from the origin, stored by HeavyDog0510::Init. */
    /* 0x1F4 */ float m_homeOrbitRadius;
    /* Current horizontal distance of the boss from the origin, updated toward m_homeOrbitRadius in
     * HeavyDog0510CtrlUnit_Move::Update. */
    /* 0x1F8 */ float m_orbitRadius;
    /* Current angular velocity around the origin (rad/sec) in HeavyDog0510CtrlUnit_Move::Update. */
    /* 0x1FC */ float m_orbitAngularSpeed;
    /* The boss task, stored by HeavyDog0510::Init and passed as parent to CreateThrowBomb. */
    /* 0x200 */ HeavyDog0510 *m_bossTask;
};
CHECK_SIZEOF_GC(HeavyDog0510VarParam, 0x204);

#endif
