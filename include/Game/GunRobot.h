#ifndef GAME_GUNROBOT_H
#define GAME_GUNROBOT_H

// Before EnemyTemplate.h, for the original's function order (see WaitActParam).
#include "Game/WaitActParam.h"

#include "Game/EnemyWalker.h"
#include "Game/GunRobotAI.h"
#include "Game/EnemyTemplate.h"
#include "Game/EffectLauncher.h"
#include "Game/EnemyWeapon.h"
#include "Game/UnkEnemySetData.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class Task;
class SetAdapter;

/* GunRobot's placement parameters (placeholder type name), in the order of the GUN_ROBOT table.
 * Pos0 is the placement point itself, so it has no coordinates. GunRobot's constructor
 * (0x8019625C) stores every default itself (see UnkEnemySetData). */
struct UnkGunRobotSetData_8019625C : public UnkEnemySetDataCommon {
    UnkGunRobotSetData_8019625C() {
        moveRange = 200.0f;
        searchRange = 0.0f;
        searchAngle = 0.0f;
        searchWidth = 100.0f;
        searchHeight = 100.0f;
        searchHeightOffset = 0.0f;
        moveSpeedRatio = 1.0f;
        appearType = 0;
        weaponType = 0;
        bodyType = 0;
        offsetX = 0.0f;
        offsetY = 0.0f;
        offsetZ = 0.0f;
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
    /* 0x1C */ int appearType;
    /* 0x20 */ int weaponType;
    /* 0x24 */ int bodyType;
    // OffsetPos_X/Y/Z: added to the position when AppearType is not 0.
    /* 0x28 */ float offsetX;
    /* 0x2C */ float offsetY;
    /* 0x30 */ float offsetZ;
    /* 0x34 */ int waitActMoveType;
    /* 0x38 */ float pos0ActionTime;
    /* 0x3C */ int pos0ActionType;
    /* 0x40 */ float pos0MoveSpeedRatio;
    /* 0x44 */ WaitActPoint pos1;
    /* 0x58 */ WaitActPoint pos2;
};
CHECK_SIZEOF(UnkGunRobotSetData_8019625C, 0x6C);

/* Original RTTI name; GunRobotAI's constructor casts the enemy's display component to it. The
 * overrides reached through secondary bases are declared in the order of their entries appended to
 * the primary vtable (0x258-0x2A0 of the USA vtable 0x8053801C); each entry is identified by the
 * adjustment thunk in the secondary vtables that branches to the same function. The wait and
 * dash methods override EnemyWalker's slots. */
class GunRobot : public EnemyWalker {
  public:
    GunRobot();
    virtual ~GunRobot();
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
    virtual bool fn_801A84AC();
    virtual void fn_801A84DC();
    virtual void fn_801919C0();
    virtual void fn_8019B3A0();
    virtual void fn_801834D4();
    virtual void fn_8019B408(EnemyMotionEventArg &event);
    virtual bool fn_8019B40C(UnkEnemyDispEvent_8019B40C *event);
    virtual float fn_8019B4E8() const;
    virtual int fn_8017E14C() const;
    virtual int fn_8017EE98();
    virtual int fn_8019B4C8();
    virtual int fn_8018019C() const;
    virtual int fn_8017FA78();
    virtual int fn_8019B4D0() const;
    virtual int fn_80180C58() const;
    virtual void fn_8019B360(SetAdapter *owner);
    virtual void fn_8019B35C(SetAdapter *owner);
    virtual void fn_801A7FA0();

    int fn_801954DC(); // returns the word at 0x28C
    /* Returns the weapon type of the placement parameters. Matching workaround: an inferred inline
     * member (name inferred); no release has a copy. fn_8019B3A0 loads the type before it builds
     * the weapon's first constructor argument (USA (GUPE8P) 0x80195AE0 against 0x80195AEC), where
     * the compiler reads an inline function's result. In the plain form the second argument names
     * the member, which is then read after the calls of the first, as in fn_8019B35C (0x80196018),
     * which reads the parameters itself. Revisit when a release with a copy turns up. */
    int GetWeaponType() const {
        return m_setData.weaponType;
    }
    // True while the status reports the attack kind of fn_8017FA78 and the control's target
    // position (fn_8017C3C8) is inside the enemy's boundary (name a placeholder).
    bool fn_8019531C();

    /* 0x270 */ UnkGunRobotSetData_8019625C m_setData;
    /* 0x2DC */ EnemyWeapon *m_weapon;
    /* 0x2E0 */ float field_0x2E0;
    /* 0x2E4 */ bool field_0x2E4;
    /* 0x2E5 */ bool field_0x2E5;
    /* 0x2E8 */ UnkRotation2 field_0x2E8;
    /* 0x2F0 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    // The shared EnemyReferer base follows at 0x2F8 (type record base list 0x8052FB68, USA).
};
CHECK_SIZEOF(GunRobot, 0x2FC);

/* Original RTTI name: the GUN_ROBOT gadget. */
class GunRobotTask : public EnemyTemplate<GunRobot, GunRobotAI> {
  public:
    GunRobotTask(Task *parent, SetAdapter *owner);
    virtual ~GunRobotTask();
    /* Allocates the enemy under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);
    static const char *s_name;
};
CHECK_SIZEOF(GunRobotTask, 0x3B0);

#endif
