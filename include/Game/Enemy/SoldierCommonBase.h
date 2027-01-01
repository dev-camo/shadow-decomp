#ifndef GAME_ENEMY_SOLDIERCOMMONBASE_H
#define GAME_ENEMY_SOLDIERCOMMONBASE_H

#include "Game/Enemy/EnemyWalkerCommon.h"
#include "Game/Player/WaitActTypes.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

struct SoldierSetData;

/* Point 0 is home. Points 1 and 2 use placement offsets. The random point has
 * its own position but copies point 0's wait settings. Names are inferred. */
struct SoldierWaitPoint {
    /* The DOL keeps the BkSoldier file's copy (USA (GUPE8P) 0x8018EE4C). */
    SoldierWaitPoint() {
        position.Clear();
        waitSec = 0.0f;
        moveSpeedRatio = 0.0f;
        waitType = 0;
    }

    /* 0x00 */ Vector3 position;
    /* 0x0C */ float waitSec;
    /* 0x10 */ float moveSpeedRatio;
    /* 0x14 */ int waitType;
};
CHECK_SIZEOF_GC(SoldierWaitPoint, 0x18);

/* Original RTTI name; BkSoldierBase and GunSoldier::GunSoldierBase derive from it. Its members
 * follow EnemyWalkerCommon's and its constructor (0x8018ED74) initialises them. Its vtable
 * (USA 0x80531B9C) adds the two pure slots 0x238 and 0x23C and overrides only the destructor: the
 * slots that the two derived classes add from 0x240 on differ in order. */
class SoldierCommonBase : public EnemyWalkerCommon {
  public:
    /* Constructor and destructor are defined in the class because both soldier files compile them.
     * The linker kept BkSoldier's vtables; of GunSoldier's it left 0x730 bytes (USA 0x805390D4) in
     * which the vtables' offset words still stand, at the same distances as in BkSoldier's (from
     * 0x805316AC on). */
    SoldierCommonBase(EnemyKind kind) : EnemyWalkerCommon(kind) {
        m_hasShield = false;
        m_appearType = 0;
        m_weaponType = 0;
        m_waitActMoveType = WAIT_ACT_MOVE_STAND;
        m_waitPointIndex = WAIT_ACT_POS0;
        m_randomMoveRange = 0.0f;
    }
    virtual ~SoldierCommonBase() {}
    /* The two slots parallel EnemyWalker. In PS2 SLUS-21261 the motion functions
     * mask the index to a byte at 0x379AF4 and 0x37DBA4. SetupWaitPoints stores the
     * move type as a byte at 0x405A88 and Moving::Enter stores the index at
     * 0x3FF96C. GameCube uses a word for each. */
    virtual int GetWaitActMotion(WaitActPointIndex index) = 0;
    virtual WaitActMoveType GetWaitActMoveType() = 0;

    void SetupWaitPoints(const SoldierSetData &parameters, const Vector3 &position);
    void SetRandomWaitPosition();

    /* PS2 SLUS-21261 keeps this helper at 0x3FF800. Moving::Enter and Update pass
     * the current index and use the returned address as the source of the destination
     * vector. GameCube inlines both calls. The name and reference type are inferred. */
    const Vector3 &GetWaitActPosition(WaitActPointIndex index) {
        if (index == WAIT_ACT_RANDOM_POS) {
            SetRandomWaitPosition();
        }
        return m_waitPoints[index].position;
    }

    /* Moving::Update sets its timer from the current point. The time and index
     * getters follow Update in USA (GUPE8P) at 0x80188DF4 and 0x80188E04.
     * In PS2 SLUS-21261 they are at 0x3FF860 and 0x3FF880. Only the calls to
     * GetWaitActTime and GetWaitActPosition use the index getter there. */
    float GetWaitActTime(WaitActPointIndex index) {
        return m_waitPoints[index].waitSec;
    }
    WaitActPointIndex GetWaitPointIndex() {
        return m_waitPointIndex;
    }
    /* SetupWaitPoints copies the weapon type from the placement parameters.
     * Matching workaround: this inline getter and its name are inferred. In SetupDisplay,
     * BkSoldierBase and GunSoldierBase load the type before building the first EnemyWeapon
     * argument (USA (GUPE8P) 0x8018DD7C before 0x8018DD88 and 0x80197C3C before 0x80197C48).
     * Reading the field directly moves the load after those calls. Revisit if a build retains
     * the getter. */
    int GetWeaponType() const {
        return m_weaponType;
    }

    /* Copied from HaveShield. GUN's HINSHI uses that setting for the motion direction
     * and clears the flag. Breaking a shield also clears it. */
    /* 0x270 */ bool m_hasShield;
    // The tables disagree on appear type 5 (WARP or HINSHI) and on weapon types.
    /* 0x274 */ int m_appearType;
    /* 0x278 */ int m_weaponType;
    /* 0x27C */ WaitActMoveType m_waitActMoveType;
    /* 0x280 */ WaitActPointIndex m_waitPointIndex;
    /* 0x284 */ float m_randomMoveRange;
    /* 0x288 */ SoldierWaitPoint m_waitPoints[4];
};
CHECK_SIZEOF_GC(SoldierCommonBase, 0x2EC);

#endif
