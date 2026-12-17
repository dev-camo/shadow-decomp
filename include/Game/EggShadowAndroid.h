#ifndef GAME_EGGSHADOWANDROID_H
#define GAME_EGGSHADOWANDROID_H

#include "Game/Enemy.h"
#include "Game/EggShadowAndroidAI.h"
#include "Game/EnemyTemplate.h"
#include "Game/EnemyWalkerCommon.h"
#include "Game/Task.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkEnemySetData.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class UnkGadgetOwner_800C9CD0;

namespace Effect {
namespace System {
class EffectElement;
} // namespace System
} // namespace Effect

namespace Test {
class EffBelt;
} // namespace Test

namespace Weapon {
class LockonTarget;
} // namespace Weapon

namespace EggShadowAndroid {

class Belt;

/* EggShadowAndroid's placement parameters (placeholder type name): the common enemy entries, then
 * the EGG_SHADOWANDROID table's MoveSpeedRatio, AppearType and OffsetPos entries. The enemy's
 * constructor (USA (GUPE8P) 0x8029D6BC) stores all the defaults itself. */
struct UnkEggShadowAndroidSetData_8029D6BC : public UnkEnemySetDataCommon {
    /* Matching workaround: like BkWorm's set data, this record assigns the six common defaults
     * instead of deriving from UnkEnemySetData, whose constructor MWCC would then stop inlining.
     * Revisit with UnkEnemySetData's workaround. */
    UnkEggShadowAndroidSetData_8029D6BC() {
        moveRange = 200.0f;
        searchRange = 0.0f;
        searchAngle = 0.0f;
        searchWidth = 100.0f;
        searchHeight = 100.0f;
        searchHeightOffset = 0.0f;
        moveSpeedRatio = 1.0f;
        appearType = 0;
        offsetX = 0.0f;
        offsetY = 0.0f;
        offsetZ = 0.0f;
    }

    /* 0x18 */ float moveSpeedRatio;
    /* 0 (STAND) or 1 (OFFSET, the table's labels). With OFFSET the placement adds the offset to
     * the start position, and the AI goes home instead of waiting. */
    /* 0x1C */ int appearType;
    /* 0x20 */ float offsetX;
    /* 0x24 */ float offsetY;
    /* 0x28 */ float offsetZ;
};
CHECK_SIZEOF(UnkEggShadowAndroidSetData_8029D6BC, 0x2C);

/* EggShadowAndroid::EggShadowAndroid (class name from RTTI, with EnemyWalkerCommon as its only
 * base): the enemy part. Its RTTI base list (USA (GUPE8P) 0x80552E28) places the
 * virtual EnemyReferer at 0x330. Override names are the slot placeholders of the classes that
 * introduce them, declared in the order of their entries appended to the primary vtable. The
 * non-virtual methods keep address placeholders; their descriptions come from their bodies. */
class EggShadowAndroid : public EnemyWalkerCommon {
  public:
    EggShadowAndroid();
    virtual ~EggShadowAndroid();
    /* Runs the walker update, records whether status slot 0x24 returns 5 to 9 (field_0x324), and
     * moves the two effect frames: 0x2C4 to model frame 1, 0x2F4 to frame 1 turned towards the
     * velocity. */
    virtual void fn_8019B3A8(float dt);
    /* For the OFFSET placement outside its boundary, passes 1 to status slot 0x3C and 0 to slot
     * 0x30; otherwise 0 and 1. */
    virtual void fn_801A7FA0();
    /* Passes the attack to the status handler when it has one of the bits 0xBF4, or bit 3 while
     * bit 0 of field_0x2B0 is clear; otherwise sets the parameter's field_0x54 to 5. An attack
     * with bit 3 also sets field_0x2A8. */
    virtual void fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    /* 0x6D when fn_801A2030 returns true, 0x67 otherwise. */
    virtual int fn_80191A58();
    /* Builds the display model from the pack's SHADOW.MTP motion. */
    virtual void fn_801919C0();
    virtual void fn_8019B3A0();
    /* Runs the status handler and clears field_0x2A8. */
    virtual void fn_801A833C(float dt);
    /* Motion event 0x5000 with kind 2: value 100 prepares a shot (fn_8029CE00) and steps the
     * frame counter field_0x29C through 0-7, value 101 fires it (fn_8029CC48). */
    virtual void fn_8019B408(EnemyMotionEventArg &event);
    virtual bool fn_8019B40C(UnkEnemyDispEvent_8019B40C *event);
    virtual float fn_8019B4E8() const;
    /* Counts field_0x2A0 down; when it passes 0 it is reset to 2 plus fn_8040EA90(5) (2 to 6,
     * or 7 in the rare case where the random float rounds up to 1.0f) and 1 or 2 is returned at
     * random, otherwise 0. */
    virtual int fn_8017E14C() const;
    virtual int fn_8017EE98();
    virtual int fn_8019B4C8();
    virtual int fn_8018019C() const;
    virtual int fn_8017FA78();
    /* 11 when status slot 0x74 returns 0, 12 otherwise. */
    virtual int fn_8019B4D0();
    virtual int fn_80180C58();
    /* 0 while field_0x324 is set, EnemyParamCommon's value otherwise. */
    virtual float fn_8019B4E0() const;
    virtual void fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_8019B360(UnkGadgetOwner_800C9CD0 *owner);

    /* Sets flags 2 and 0x1D from bits 0 and 1 of field_0x2AC, adds (0, -320, 0) to the character
     * info's field_0x24 and passes the position, field_0x18, field_0x24, the up vector (0, 1, 0)
     * and the flags to fn_80093728, then calls fn_8040CE60 on field_0x24. */
    void fn_8029C648();
    /* Returns the byte at 0x2A8. */
    bool fn_8029C75C();
    /* fn_8029C764 and fn_8029C7D0 work on the effect whose weak pointer is at 0x2BC,
     * fn_8029C870 and fn_8029C8DC on the one at 0x2B4; each first tests whether the pointer has
     * expired. */
    void fn_8029C764();
    void fn_8029C7D0();
    void fn_8029C870();
    void fn_8029C8DC();
    /* Stops the belt at 0x2A4 (Belt::fn_8029D83C) and clears the pointer, when it is set. */
    void fn_8029C97C();
    /* When the pointer at 0x2A4 is null, stores in it a new belt built with this enemy. */
    void fn_8029C9BC();
    /* Fires a shot from model frame (field_0x29C + 1) * 1000 at the lock-on target at 0x328,
     * then releases the target (behaviour inferred). */
    void fn_8029CC48();
    /* Resets the shared pointer at 0x328 when it is set. */
    void fn_8029CDD0();
    /* Stores a new lock-on target at 0x328 and, when the character info that fn_800A8A7C returns
     * for the position is a Player::PlayerBase with an object at 0x24C, aims it at that object's
     * target (behaviour inferred). */
    void fn_8029CE00();

    /* 0x270 */ UnkEggShadowAndroidSetData_8029D6BC m_setData;
    /* 0x29C */ unsigned int field_0x29C;
    /* Matching workaround: mutable because the const override fn_8017E14C counts it down (the
     * const of that slot is a placeholder choice shared by every enemy). */
    /* 0x2A0 */ mutable int field_0x2A0;
    /* The belt task (fn_8029C9BC, fn_8029C97C). Belt::Update can finish the task by itself
     * without clearing this pointer, which fn_8029C97C then still uses (original behaviour). */
    /* 0x2A4 */ Belt *field_0x2A4;
    /* 0x2A8 */ bool field_0x2A8;
    /* Bit 1 is set from the RejectHoming state's Enter to its Exit; fn_8029C648 reads bits 0
     * and 1. */
    /* 0x2AC */ UnkBitFlags_80014E04 field_0x2AC;
    /* Bit 0 is set by the Falling, HomingJump, RejectHoming and Jump states' Enter and cleared
     * by their Exit. */
    /* 0x2B0 */ UnkBitFlags_80014E04 field_0x2B0;
    /* Effect 0x23 on the frame at 0x2C4 (fn_8029C8DC, fn_8029C870). */
    /* 0x2B4 */ boost::weak_ptr<Effect::System::EffectElement> field_0x2B4;
    /* Effect 0x24 on the frame at 0x2F4 (fn_8029C7D0, fn_8029C764). */
    /* 0x2BC */ boost::weak_ptr<Effect::System::EffectElement> field_0x2BC;
    /* 0x2C4 */ Fn8040Matrix34 field_0x2C4;
    /* 0x2F4 */ Fn8040Matrix34 field_0x2F4;
    /* 0x324 */ bool field_0x324;
    /* 0x328 */ boost::shared_ptr<Weapon::LockonTarget> field_0x328;
};
CHECK_SIZEOF(EggShadowAndroid, 0x334);

/* EggShadowAndroid::Belt (class name from RTTI; its task name is "Android Belt"): a task that keeps
 * a Test::EffBelt following the enemy's model frame 1 and the enemy's effect at 0x2BC running. */
class Belt : public Task {
  public:
    Belt(Task *parent, EggShadowAndroid *owner, float width);
    virtual ~Belt();
    /* Adds the owner's model frame 1 as a belt point while the belt task is alive; finishes this
     * task once the belt is gone. */
    virtual void Update(float dt);
    /* Stops the belt and the owner's effect (fn_8029C764). */
    void fn_8029D83C();

    /* 0x28 */ Test::EffBelt *m_belt;
    /* 0x2C */ EggShadowAndroid *m_owner;
};
CHECK_SIZEOF(Belt, 0x30);

/* EggShadowAndroid::EggShadowAndroidTask (class name from RTTI): the EGG_SHADOWANDROID gadget. */
class EggShadowAndroidTask : public EnemyTemplate<EggShadowAndroid, EggShadowAndroidAI> {
  public:
    EggShadowAndroidTask(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~EggShadowAndroidTask();
    /* Allocates the enemy under task layer 14 (name inferred). */
    static void Create(UnkGadgetOwner_800C9CD0 *owner);
    static const char *s_name;
};
CHECK_SIZEOF(EggShadowAndroidTask, 0x3E8);

} // namespace EggShadowAndroid

/* Original address-named accessors (C linkage like Enemy.h's). Both return the address of a
 * vector in the enemy's character info: field_0x18 (fn_8028F324; the DOL's only copy is at
 * 0x8028F324, USA) and field_0x24 (fn_8029C750, in the enemy's file). Their bodies call the
 * shared pointer's operator->, so they are not expanded at their callers. */
extern "C" {
Fn8040Vector3 *fn_8028F324(Enemy *enemy);
Fn8040Vector3 *fn_8029C750(Enemy *enemy);
}

#endif
