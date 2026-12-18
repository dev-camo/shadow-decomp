#ifndef GAME_GUNROBOT_H
#define GAME_GUNROBOT_H

#include "Game/EnemyWalker.h"
#include "Game/EnemyTemplate.h"
#include "Game/GunRobotAI.h"
#include "Game/EnemyWeapon.h"
#include "Game/UnkEnemySetData.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class UnkGadgetOwner_800C9CD0;

/* GunRobot's placement parameters (placeholder type name): the same record as EggPawn's with
 * AppearType, WeaponType and BodyType in place of HaveShield, WeaponType and AppearType, and the
 * offset entries in x, y, z order, named after the GUN_ROBOT table. */
struct UnkGunRobotSetData_8019625C : public UnkEnemySetDataCommon {
    /* Matching workaround: this record repeats UnkEnemySetData's seven defaults instead of
     * deriving from UnkEnemySetData (the same inlining limit as the workaround there). Derived
     * from it, MWCC no longer expands this constructor into GunRobot's (0x8019625C, USA): a
     * weak constructor appears, as in EggPawn's record. Revisit with UnkEnemySetData's
     * workaround. */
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
        offsetPosX = 0.0f;
        offsetPosY = 0.0f;
        offsetPosZ = 0.0f;
        waitActMoveType = 0;
        pos0ActionTime = 3.0f;
        pos0ActionType = 0;
        pos0MoveSpeedRatio = 1.0f;
        pos1X = 0.0f;
        pos1Z = 0.0f;
        pos1ActionTime = 3.0f;
        pos1ActionType = 0;
        pos1MoveSpeedRatio = 1.0f;
        pos2X = 0.0f;
        pos2Z = 0.0f;
        pos2ActionTime = 3.0f;
        pos2ActionType = 0;
        pos2MoveSpeedRatio = 1.0f;
    }

    /* The action time, action type and move speed ratio of wait action position index: those of
     * position 1 or 2, or of position 0 for any other index (names inferred from the table). */
    float GetActionTime(int index) const;
    int GetActionType(int index) const;
    float GetMoveSpeedRatio(int index) const;

    /* 0x18 */ float moveSpeedRatio;
    /* 0x1C */ int appearType; /* 0 to 3: WAIT_ACT, OFFSET, WARP, XXX (the table's labels) */
    /* 0x20 */ int weaponType; /* 0 to 5: AUTORIFLE to LASERRIFLE */
    /* 0x24 */ int bodyType;   /* 0 or 1: TYPE_A, TYPE_B */
    /* 0x28 */ float offsetPosX;
    /* 0x2C */ float offsetPosY;
    /* 0x30 */ float offsetPosZ;
    /* 0x34 */ int waitActMoveType; /* 0 to 3: STAND, LINEAR, TRIANGLE, RANDOM */
    /* 0x38 */ float pos0ActionTime;
    /* 0x3C */ int pos0ActionType; /* 0 to 2: NONE, ATTACK, HIDE */
    /* 0x40 */ float pos0MoveSpeedRatio;
    /* 0x44 */ float pos1X;
    /* 0x48 */ float pos1Z;
    /* 0x4C */ float pos1ActionTime;
    /* 0x50 */ int pos1ActionType;
    /* 0x54 */ float pos1MoveSpeedRatio;
    /* 0x58 */ float pos2X;
    /* 0x5C */ float pos2Z;
    /* 0x60 */ float pos2ActionTime;
    /* 0x64 */ int pos2ActionType;
    /* 0x68 */ float pos2MoveSpeedRatio;
};
CHECK_SIZEOF(UnkGunRobotSetData_8019625C, 0x6C);

/* Original RTTI name; GunRobotAI's constructor casts the enemy's display component to it. Only
 * the destructor, the overrides and the member function GunRobotAI calls are declared, and its
 * own storage is not classified. The overrides reached through secondary bases are declared in
 * the order of their entries appended to the primary vtable (0x258-0x2A0 of the USA vtable
 * 0x8053801C); each entry is identified by the adjustment thunk in the secondary vtables that
 * branches to the same function. Method names are the slot placeholders of the classes that
 * introduce them. */
class GunRobot : public EnemyWalker {
  public:
    GunRobot();
    virtual ~GunRobot();
    virtual float fn_8017C5CC(int);
    virtual int fn_8017C5A8(int);
    virtual float fn_8017C584(int);
    virtual Fn8040Vector3 fn_8017C494(int) const;
    virtual float fn_8017C48C() const;
    virtual int fn_8017C3D4(int);
    virtual int fn_8017C3CC();
    virtual int fn_8017C70C() const;
    virtual int fn_80191A58();
    virtual bool fn_801A84AC();
    virtual void fn_801A84DC();
    virtual void fn_801919C0();
    virtual void fn_8019B3A0();
    virtual void fn_801834D4();
    virtual void fn_8019B3A8(float dt);
    virtual void fn_8019B408(EnemyMotionEventArg &event);
    virtual bool fn_8019B40C(UnkEnemyDispEvent_8019B40C *event);
    virtual float fn_8019B4E8() const;
    virtual int fn_8017E14C() const;
    virtual int fn_8017EE98();
    virtual int fn_8019B4C8();
    bool fn_8019531C();
    virtual int fn_8018019C() const;
    virtual int fn_8017FA78();
    virtual int fn_8019B4D0();
    virtual int fn_80180C58();
    virtual void fn_8019B360(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_801A7FA0();

    int fn_801954DC(); // returns the word at 0x28C

    /* 0x270 */ UnkGunRobotSetData_8019625C m_setData;
    /* 0x2DC */ EnemyWeapon *m_weapon; /* deleted through its virtual destructor */
    /* 0x2E0 */ float field_0x2E0;
    /* 0x2E4 */ bool field_0x2E4;
    /* 0x2E5 */ bool field_0x2E5;
    /* 0x2E8 */ Fn8040Vector2 field_0x2E8;
    /* 0x2F0 */ boost::weak_ptr<Effect::System::EffectElement> field_0x2F0;
};
CHECK_SIZEOF(GunRobot, 0x2FC);

/* Original RTTI name: the GunRobot enemy task, GunRobot with GunRobotAI. */
class GunRobotTask : public EnemyTemplate<GunRobot, GunRobotAI> {
  public:
    GunRobotTask(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~GunRobotTask();

    static void Create(UnkGadgetOwner_800C9CD0 *owner);
    static const char *s_name;
};
CHECK_SIZEOF(GunRobotTask, 0x3B0);

#endif
