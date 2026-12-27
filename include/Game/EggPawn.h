#ifndef GAME_EGGPAWN_H
#define GAME_EGGPAWN_H

// Before EnemyTemplate.h, for the original's function order (see WaitActParam).
#include "Game/WaitActParam.h"

#include "Game/EnemyWalker.h"
#include "Game/EggPawnAI.h"
#include "Game/EnemyTemplate.h"
#include "Game/UnkEnemySetData.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class EnemyShield;
class EnemyWeapon;
class Task;
class SetAdapter;

/* EggPawnBase's placement parameters (placeholder type name): the common enemy entries, then the
 * EGG_PAWN table's MoveSpeedRatio to Pos2_MoveSpeedRatio entries, named after the table. The
 * three positions 0 to 2 of the wait action each have an action time, action type and move speed
 * ratio. GetWaitActPosition adds the X and Z offsets of points 1 and 2 to the placement
 * position. */
struct UnkEggPawnSetData_8017D620 : public UnkEnemySetDataCommon {
    /* Repeats UnkEnemySetData's seven defaults instead of deriving from that record: the original
     * expands this constructor in EggPawnBase's (see UnkEnemySetData). */
    UnkEggPawnSetData_8017D620() {
        moveRange = 200.0f;
        searchRange = 0.0f;
        searchAngle = 0.0f;
        searchWidth = 100.0f;
        searchHeight = 100.0f;
        searchHeightOffset = 0.0f;
        moveSpeedRatio = 1.0f;
        haveShield = 0;
        weaponType = 0;
        appearType = 0;
        offsetPosX = 0.0f;
        offsetPosZ = 0.0f;
        offsetPosY = 0.0f;
        waitActMoveType = 0;
        pos0ActionTime = 3.0f;
        pos0ActionType = 0;
        pos0MoveSpeedRatio = 1.0f;
        pos1.x = 0.0f;
        pos1.z = 0.0f;
        pos1.actionTime = 3.0f;
        pos1.actionType = 0;
        pos1.moveSpeedRatio = 1.0f;
        pos2.x = 0.0f;
        pos2.z = 0.0f;
        pos2.actionTime = 3.0f;
        pos2.actionType = 0;
        pos2.moveSpeedRatio = 1.0f;
    }

    /* 0x18 */ float moveSpeedRatio;
    /* 0x1C */ int haveShield;
    /* 0x20 */ int weaponType; /* 0 to 3: NONE, AUTORIFLE, BAZOOKA, LANCE (the table's labels) */
    /* 0x24 */ int appearType; /* 0 to 3: WAIT_ACT, OFFSET, WARP, DASH */
    /* 0x28 */ float offsetPosX;
    /* 0x2C */ float offsetPosZ;
    /* 0x30 */ float offsetPosY;
    /* 0x34 */ int waitActMoveType; /* 0 to 3: STAND, LINEAR, TRIANGLE, RANDOM */
    /* 0x38 */ float pos0ActionTime;
    /* 0x3C */ int pos0ActionType; /* 0 to 2: NONE, ATTACK, HIDE */
    /* 0x40 */ float pos0MoveSpeedRatio;
    /* 0x44 */ WaitActPoint pos1;
    /* 0x58 */ WaitActPoint pos2;
};
CHECK_SIZEOF(UnkEggPawnSetData_8017D620, 0x6C);

/* Original RTTI name. The wait and dash methods override EnemyWalker's slots. The
 * overrides reached through secondary bases follow the order of their entries at
 * 0x258 to 0x2A0 in the USA (GUPE8P) primary vtable, 0x8052D034. */
class EggPawnBase : public EnemyWalker {
  public:
    EggPawnBase();
    virtual ~EggPawnBase();
    virtual void fn_8019B3A8(float dt);
    virtual float GetWaitActMoveSpeedRatio(WaitActPointIndex index);
    virtual int GetWaitActType(WaitActPointIndex index);
    virtual float GetWaitActTime(WaitActPointIndex index);
    virtual Vector3 GetWaitActPosition(WaitActPointIndex index) const;
    virtual float GetRandomMoveRange() const;
    virtual int GetWaitActMotion(WaitActPointIndex index);
    virtual WaitActMoveType GetWaitActMoveType();
    virtual int GetDashMotion() const;
    virtual ScoreId GetScoreId();
    virtual void fn_801A84DC();
    virtual void fn_8019B360(SetAdapter *owner);
    virtual void fn_8019B35C(SetAdapter *owner);
    virtual void fn_801A7FA0();
    virtual void fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    virtual int fn_8017E14C() const;
    virtual int fn_8017EE98();
    virtual int fn_8019B4C8();
    virtual int fn_8018019C() const;
    virtual int fn_8017FA78();
    virtual int fn_8019B4D0() const;
    virtual int fn_8019B4D8();
    virtual int fn_80180C58() const;
    virtual float fn_80181F04() const;
    virtual void fn_8019B3A0();
    virtual void fn_801919C0();
    virtual bool fn_8019B40C(UnkEnemyDispEvent_8019B40C *event);
    virtual void fn_8019B408(EnemyMotionEventArg &event);

    bool fn_8017C8B4(); // returns the byte at 0x270
    int fn_8017C8BC();  // returns the word at 0x294
    int fn_8017C8C4();  // returns the word at 0x298
    /* Creates the shield (fn_801A752C with model part 3 and the id 0xD4A) and returns a weak
     * pointer to it. */
    boost::weak_ptr<EnemyShield> fn_8017D22C();

    /* Set while the enemy has its shield: the parameters' HaveShield sets it, and losing the
     * shield to an attack clears it (meaning inferred). */
    /* 0x270 */ bool field_0x270;
    /* 0x274 */ UnkEggPawnSetData_8017D620 m_setData;
    /* 0x2E0 */ EnemyWeapon *field_0x2E0; /* created for a weapon type other than NONE */
    /* 0x2E4 */ boost::weak_ptr<EnemyShield> field_0x2E4; /* created while field_0x270 is set */
    /* Set to 1 for appear type WARP; slot 0x38 subtracts the float that fn_8017C3B0 returns. */
    /* 0x2EC */ float field_0x2EC;
    /* Set, with a call of display slot 0x50, the first time slot 0x38's subtraction leaves the
     * countdown at 0 or above. */
    /* 0x2F0 */ bool field_0x2F0;
    /* 0x2F1 */ bool field_0x2F1; /* set by display event 0x22 and cleared by each slot 0x10 call */
};
CHECK_SIZEOF(EggPawnBase, 0x2F8);

/* Original RTTI name: the EGG_PAWN gadget. */
class EggPawn : public EnemyTemplate<EggPawnBase, EggPawnAI> {
  public:
    EggPawn(Task *parent, SetAdapter *owner);
    virtual ~EggPawn();
    /* Allocates the enemy under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);
    static const char *s_name;
};
CHECK_SIZEOF(EggPawn, 0x3B0);

#endif
