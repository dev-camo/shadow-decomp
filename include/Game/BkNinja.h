#ifndef GAME_BKNINJA_H
#define GAME_BKNINJA_H

#include "Game/EnemyWalkerCommon.h"
#include "Game/BkNinjaAI.h"
#include "Game/EnemyTemplate.h"
#include "Game/UnkEnemySetData.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class EnemyWeapon;
struct _stMtnCallbackParam;
class Task;
class UnkGadgetOwner_800C9CD0;

namespace Vehicle {
class TVehicleBase;
} // namespace Vehicle

namespace BkNinja {

/* BkNinja's placement parameters (placeholder type name): the common enemy entries, then the
 * BK_NINJA table's MoveSpeedRatio to Pos1_DisappearTime entries, named after the table. The
 * constructor stores the table's defaults. */
struct UnkBkNinjaSetData_802AD968 : public UnkEnemySetDataCommon {
    /* Matching workaround: this record repeats UnkEnemySetData's seven defaults instead of
     * deriving from UnkEnemySetData (the same inlining limit as the workaround there). Derived
     * from it, MWCC no longer inlines this constructor into BkNinja's: a weak
     * __ct__Q27BkNinja26UnkBkNinjaSetData_802AD968Fv (0x78 bytes) appears and BkNinja's
     * constructor shrinks from 98 to 72 words. Revisit with UnkEnemySetData's workaround, when
     * the original constructor structure is known or the inline depth limit is understood. */
    UnkBkNinjaSetData_802AD968() {
        moveRange = 200.0f;
        searchRange = 0.0f;
        searchAngle = 0.0f;
        searchWidth = 100.0f;
        searchHeight = 100.0f;
        searchHeightOffset = 0.0f;
        moveSpeedRatio = 1.0f;
        appearType = 0;
        shootCount = 1;
        attackInterval = 1.0f;
        waitInterval = 1.0f;
        pos0X = 0.0f;
        pos0Y = 0.0f;
        pos0Z = 0.0f;
        pos0AngY = 0.0f;
        pos0WaitType = 0;
        pos0DisappearTime = 0.0f;
        pos1X = 0.0f;
        pos1Y = 0.0f;
        pos1Z = 0.0f;
        pos1AngY = 0.0f;
        pos1WaitType = 0;
        pos1DisappearTime = 0.0f;
    }

    /* 0x18 */ float moveSpeedRatio;
    /* 0x1C */ int appearType; /* 0 to 3 */
    /* 0x20 */ int shootCount;
    /* 0x24 */ float attackInterval;
    /* 0x28 */ float waitInterval;
    /* 0x2C */ float pos0X;
    /* 0x30 */ float pos0Y;
    /* 0x34 */ float pos0Z;
    /* 0x38 */ float pos0AngY;
    /* 0x3C */ int pos0WaitType; /* 0 to 3 */
    /* 0x40 */ float pos0DisappearTime;
    /* 0x44 */ float pos1X;
    /* 0x48 */ float pos1Y;
    /* 0x4C */ float pos1Z;
    /* 0x50 */ float pos1AngY;
    /* 0x54 */ int pos1WaitType; /* 0 to 3 */
    /* 0x58 */ float pos1DisappearTime;
};
CHECK_SIZEOF(UnkBkNinjaSetData_802AD968, 0x5C);

/* BkNinja::BkNinja (class name from RTTI, with EnemyWalkerCommon as its only base). It declares
 * no virtual functions of its own: the overrides reached through secondary bases are declared in
 * the order of their entries appended to the primary vtable (0x238-0x29C of the USA (GUPE8P)
 * vtable 0x8055566C). Method names are the slot placeholders of the classes that introduce them. */
class BkNinja : public EnemyWalkerCommon {
  public:
    BkNinja();
    virtual ~BkNinja();
    virtual void fn_8019B3A8(float dt);
    virtual void fn_801A7FA0();
    virtual void fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    virtual int fn_80191A58();
    virtual unsigned char fn_8017B748();
    virtual unsigned char fn_8017B770();
    virtual float fn_8017B8D4();
    virtual void fn_801919C0();
    virtual void fn_8019B3A0();
    virtual void fn_8019B408(EnemyMotionEventArg &event);
    virtual bool fn_8019B40C(UnkEnemyDispEvent_8019B40C *event);
    virtual void fn_801812C8();
    virtual const Fn8040Matrix34 *fn_8019B3AC();
    virtual float fn_8019B4E8() const;
    virtual int fn_8017E14C() const;
    virtual int fn_8017EE98();
    virtual int fn_8019B4C8();
    virtual int fn_8018019C() const;
    virtual int fn_8017FA78();
    virtual int fn_8019B4D0() const;
    virtual int fn_80180C58() const;
    virtual float fn_8019B4E0() const;
    virtual void fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_8019B360(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_801A84D4();
    virtual void fn_801A84DC();
    virtual void fn_8019B43C(float deltaTime);

    /* True when fn_8017FA78's state is the status state and the control's target position
     * (fn_8017C3C8) lies inside m_boundary (behaviour from its body). */
    bool fn_802AC26C();
    void fn_802AC2F8();
    void fn_802AC368();
    /* Leaves the vehicle: tells it the rider is gone (fn_801B6718), forgets it and clears the
     * rotation's x and z (behaviour from its body). */
    void fn_802AC6D8();
    void fn_802AC828();
    /* The wait type (0 to 3) of the current point mapped through lbl_804FCF50. */
    int fn_802AC9A4();
    /* A random point on the ground within the move range around center (fn_802AD404, behaviour
     * inferred); the enemy's home after ten misses. */
    Fn8040Vector3 fn_802AD404(const Fn8040Vector3 &center, float radius);
    /* Switches between the two placement points (0 and 1). */
    void fn_802AD778();
    float fn_802AD798();
    float fn_802AD7B4() const;
    float fn_802AD7D8(int index) const;
    Fn8040Vector3 fn_802AD810() const;
    Fn8040Vector3 fn_802AD840(int index) const;
    /* Returns the set data's waitInterval (behaviour from its body). Defined in BkNinjaAI's file,
     * where WaitWarp's Update calls it (0x802AEB94 in USA (GUPE8P)). */
    float fn_802AEB94();

    /* 0x270 */ UnkBkNinjaSetData_802AD968 m_setData;
    /* 0x2CC */ EnemyWeapon *field_0x2CC;
    /* 0x2D0 */ int field_0x2D0;
    /* fn_8017B748 and fn_8017B770 return 0 while it is set. */
    /* 0x2D4 */ bool field_0x2D4;
    /* The vehicle the enemy rides (set by fn_8019B3A0 for appear type 3). */
    /* 0x2D8 */ boost::weak_ptr<Vehicle::TVehicleBase> field_0x2D8;
    /* 0x2E0 */ bool field_0x2E0;
    /* 0x2E4 */ Fn8040Matrix34 field_0x2E4;
    /* 0x314 */ float field_0x314;
    /* Starts at a random 8-12. */
    /* 0x318 */ float field_0x318;
    /* The head's two turn angles, eased towards their targets (clamped to 30 and 10 degrees) by
     * the motion callback fn_802ADAF0. */
    /* 0x31C */ Fn8040Vector2 field_0x31C;
};
CHECK_SIZEOF(BkNinja, 0x328);

/* BkNinja::BkNinjaTask (class name from RTTI): the BK_NINJA gadget. */
class BkNinjaTask : public EnemyTemplate<BkNinja, BkNinjaAI> {
  public:
    BkNinjaTask(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~BkNinjaTask();
    /* Allocates the enemy under task layer 14 (name inferred). */
    static void Create(UnkGadgetOwner_800C9CD0 *owner);
    static const char *s_name;
};
CHECK_SIZEOF(BkNinjaTask, 0x3D8);

} // namespace BkNinja

#endif
