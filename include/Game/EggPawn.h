#ifndef GAME_EGGPAWN_H
#define GAME_EGGPAWN_H

#include "Game/EnemyWalker.h"
#include "Game/EggPawnAI.h"
#include "Game/EnemyTemplate.h"
#include "Game/UnkEnemySetData.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class EnemyShield;
class EnemyWeapon;
class Task;
class UnkGadgetOwner_800C9CD0;

/* EggPawnBase's placement parameters (placeholder type name): the common enemy entries, then the
 * EGG_PAWN table's MoveSpeedRatio to Pos2_MoveSpeedRatio entries, named after the table. The
 * three positions 0 to 2 of the wait action each have an action time, action type and move speed
 * ratio; positions 1 and 2 also have x and z offsets, which slot 0x244 (fn_8017C494) adds to the
 * enemy's field_0x48. */
struct UnkEggPawnSetData_8017D620 : public UnkEnemySetDataCommon {
    /* Matching workaround: this record repeats UnkEnemySetData's seven defaults instead of
     * deriving from UnkEnemySetData (the same inlining limit as the workaround there). Derived
     * from it, MWCC no longer expands this constructor into EggPawnBase's (0x8017D620, USA): a
     * weak __ct__26UnkEggPawnSetData_8017D620Fv (0x88 bytes) appears and EggPawnBase's
     * constructor shrinks from 0x168 to 0xF0 bytes. Revisit with UnkEnemySetData's workaround. */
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
CHECK_SIZEOF(UnkEggPawnSetData_8017D620, 0x6C);

/* Original RTTI name. Method names are the slot placeholders of the classes that introduce them;
 * the declaration order of the overrides reached through secondary bases is the order of their
 * entries appended to the primary vtable (0x258-0x2A0 of the USA vtable 0x8052D034). */
class EggPawnBase : public EnemyWalker {
  public:
    EggPawnBase();
    virtual ~EggPawnBase();
    virtual void fn_8019B3A8(float dt);
    virtual float fn_8017C5CC(int index);
    virtual int fn_8017C5A8(int index);
    virtual float fn_8017C584(int index);
    virtual Fn8040Vector3 fn_8017C494(int index) const;
    virtual float fn_8017C48C() const;
    virtual int fn_8017C3D4(int index);
    virtual int fn_8017C3CC();
    virtual int fn_8017C70C() const;
    virtual int fn_80191A58();
    virtual void fn_801A84DC();
    virtual void fn_8019B360(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner);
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
    EggPawn(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~EggPawn();
    /* Allocates the enemy under task layer 14 (name inferred). */
    static void Create(UnkGadgetOwner_800C9CD0 *owner);
    static const char *s_name;
};
CHECK_SIZEOF(EggPawn, 0x3B0);

#endif
