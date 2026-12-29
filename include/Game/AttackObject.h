#ifndef GAME_ATTACKOBJECT_H
#define GAME_ATTACKOBJECT_H

#include "Game/AttackLevel.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/RotateOrder.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Collision {
class CollisionDetail;
} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

/* The block that AttackObject's constructor copies to its m_params (name inferred; the original
 * type is unknown). Its implicit copy constructor is the out-of-line copy at USA (GUPE8P)
 * 0x801997F0. */
struct AttackObjectParams {
    /* Defined in the struct: the original's copy (0x801910D4, USA) follows BkWingLarge's static
     * initializer. The parameters follow the fields in order; the position and rotation are taken
     * by value (the caller copies both). */
    AttackObjectParams(float time, void *collision, RotateOrder order, int group, float damage,
                       AttackLevel strength, int kindFlags, AttackLevel defense, Vector3 position,
                       Angle3 rotation) {
        field_0x0 = time;
        field_0x4 = collision;
        rotateOrder = order;
        cullingGroup = group;
        this->damage = damage;
        this->strength = strength;
        this->kindFlags = kindFlags;
        this->defense = defense;
        field_0x20 = position;
        field_0x2C = rotation;
    }

    /* The time after which the object's timer calls fn_80198D58 (see fn_80198D84); the
     * constructor replaces a negative value with 1/60. */
    /* 0x00 */ float field_0x0;
    /* The collision data for the probe: the constructor creates m_probe from it with
     * CharaColliManager::Create when it is not null. */
    /* 0x04 */ void *field_0x4;
    /* 0x08 */ RotateOrder rotateOrder;
    /* 0x0C */ int cullingGroup; /* of the probe */
    /* What the attack object gets (SetAttack and SetDamageCallback). No attack is strong enough for
     * a defense of 6: then the constructor installs no damage callback. */
    /* 0x10 */ float damage;
    /* 0x14 */ AttackLevel strength;
    /* 0x18 */ int kindFlags;
    /* 0x1C */ AttackLevel defense;
    /* 0x20 */ Vector3 field_0x20; /* the initial position */
    /* 0x2C */ Angle3 field_0x2C;  /* the initial rotation */
};
CHECK_OFFSETOF(AttackObjectParams, damage, 0x10);
CHECK_OFFSETOF(AttackObjectParams, defense, 0x1C);
CHECK_OFFSETOF(AttackObjectParams, field_0x20, 0x20);
CHECK_OFFSETOF(AttackObjectParams, field_0x2C, 0x2C);
CHECK_SIZEOF(AttackObjectParams, 0x38);

/* AttackObject (class name from RTTI): an object with a position, a rotation and a probe whose
 * attack object calls back into it. FlyingObject derives from it, and BkWingLargeAirCutter's
 * vtable extends FlyingObject's. The original's copies of the inline functions declared here are
 * in BkWingLarge's file, at USA (GUPE8P) 0x80190C04-0x80191028. The method names are
 * placeholders. */
class AttackObject {
  public:
    /* Stores zero rotations at 0x1C and 0x28 and copies params to m_params, where a negative
     * field_0x0 is replaced with 1/60. Clears the timer and field_0x70 to field_0x74 and sets both
     * positions to m_params.field_0x20 and both rotations to m_params.field_0x2C. When
     * m_params.field_0x4 is not null, the probe is created from it at m_position and m_rotation
     * (CharaColliManager::Create with rotateOrder and cullingGroup) without an owner. When the
     * probe exists and its attack object (CreateAttack) locks, the attack object gets the callbacks
     * OnHitBefore and OnHitAfter (SetAttack) and, unless its defense is 6, OnDamage
     * (SetDamageCallback). */
    AttackObject(const AttackObjectParams &params);
    /* Releases the probe (fn_80198F24). */
    virtual ~AttackObject();
    virtual void fn_80190F94() {
        field_0x70 = true;
    }
    /* The bool result is inferred, as for field_0x70. */
    virtual bool fn_80190C04() {
        return field_0x70;
    }
    /* The attack's callback before a hit: stores param.m_point minus m_position, normalised
     * (Vector3::Normalized), in param.m_direction and calls fn_80190FA0. */
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The attack's callback after a hit; it does nothing. */
    virtual void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The damage callback: blocks the attack and calls fn_80190FCC. */
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Tests the segment from field_0x10 to m_position against the land (FindNearestHit with
     * COLLISION_QUERY_LAND). When it meets something, returns fn_80190FF8 for the nearest hit and
     * the flags of its range and deletes the result; otherwise returns 0. The int result is
     * inferred. */
    virtual int fn_80198DD8();
    /* Adds g_gameState.frameTime.character.time to the timer and calls fn_80198D58 once the timer
     * is greater than m_params.field_0x0. The empty parameter list is inferred. */
    virtual void fn_80198D84();
    /* Calls fn_80190F94. */
    virtual void fn_80198D58();
    virtual void fn_80190FA0(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
        fn_80198D58();
    }
    virtual void fn_80190FCC(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
        fn_80198D58();
    }
    /* The int result and the parameter types follow fn_80198DD8's call (inferred). */
    virtual int fn_80190FF8(SonicteamUSA::System::Collision::CollisionDetail *detail, u32 arg1) {
        fn_80198D58();
        return 1;
    }
    virtual void fn_80198BE0(float dt) = 0;

    /* Resets the probe through CharaColliManager::Release when there is one. */
    void fn_80198F24();

    /* 0x04 */ Vector3 m_position; /* name inferred: passed to the probe's SetPosition */
    /* The position before the last move (inferred: FlyingObject copies m_position here first). */
    /* 0x10 */ Vector3 field_0x10;
    /* 0x1C */ Angle3 m_rotation; /* name inferred: passed to the probe's SetRotation */
    /* 0x28 */ Angle3 field_0x28;
    /* 0x34 */ AttackObjectParams m_params;
    /* 0x6C */ float field_0x6C; /* the timer of fn_80198D84 */
    /* 0x70 */ bool field_0x70;  /* bool inferred: only 0 and 1 are stored */
    /* 0x71 */ u8 field_0x71;
    /* 0x72 */ u8 field_0x72;
    /* 0x74 */ int field_0x74;
    /* The probe (name inferred). */
    /* 0x78 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;

  private:
    /* Reconstruction safeguard: the probe's attack object keeps callbacks bound to this object's
     * address, so copying is declared private and left undefined. */
    AttackObject(const AttackObject &);
    AttackObject &operator=(const AttackObject &);
};
CHECK_OFFSETOF(AttackObject, m_position, 0x04);
CHECK_OFFSETOF(AttackObject, field_0x10, 0x10);
CHECK_OFFSETOF(AttackObject, m_rotation, 0x1C);
CHECK_OFFSETOF(AttackObject, field_0x28, 0x28);
CHECK_OFFSETOF(AttackObject, m_params, 0x34);
CHECK_OFFSETOF(AttackObject, field_0x6C, 0x6C);
CHECK_OFFSETOF(AttackObject, field_0x70, 0x70);
CHECK_OFFSETOF(AttackObject, field_0x71, 0x71);
CHECK_OFFSETOF(AttackObject, field_0x72, 0x72);
CHECK_OFFSETOF(AttackObject, field_0x74, 0x74);
CHECK_OFFSETOF(AttackObject, m_probe, 0x78);
CHECK_SIZEOF(AttackObject, 0x80);

/* The 0x18-byte block that FlyingObject's constructor copies to 0x8C (name inferred). The
 * constructor (0x80190E50, in BkWingLarge's file) copies six words, and
 * BkWingLargeAirCutter's factory passes the block at 0x80532428. */
struct FlyingObjectParams {
    /* 0x00 */ float field_0x0; /* returned by fn_80190F8C */
    /* 0x04 */ u8 field_0x4[0xC - 0x4];
    /* 0x0C */ float field_0xC; /* fn_80198BE0 subtracts it times dt from m_position.y */
    /* 0x10 */ u32 field_0x10;  /* fn_80198BE0 calls fn_80198DD8 when bit 0 is set */
    /* 0x14 */ int field_0x14;  /* fn_80198BE0 calls fn_80190F88 when it is not negative */
};
CHECK_OFFSETOF(FlyingObjectParams, field_0xC, 0xC);
CHECK_OFFSETOF(FlyingObjectParams, field_0x10, 0x10);
CHECK_OFFSETOF(FlyingObjectParams, field_0x14, 0x14);
CHECK_SIZEOF(FlyingObjectParams, 0x18);

/* FlyingObject (class name from RTTI, with AttackObject as its only base). The constructor's
 * copy of the block ends at 0xA4; whether members follow is unknown. */
class FlyingObject : public AttackObject {
  public:
    /* BkWingLargeAirCutter's constructor calls the copy of this one (0x80190E50, USA (GUPE8P)). In
     * the PS2 release (SLUS-21261) it contains this code and calls Angle3's constructor for
     * field_0x80 (0x420FCC). */
    FlyingObject(const FlyingObjectParams &params, const AttackObjectParams &attack)
        : AttackObject(attack), field_0x8C(params) {}

    /* dt is inferred to be the frame time: it scales the move. Calls fn_80198D84, and
     * fn_80190F88 when field_0x8C.field_0x14 is not negative, then copies m_position to field_0x10
     * and moves m_position by (0, 0, -dt * fn_80190F8C()) turned about z, x and y by m_rotation
     * (RotateZ, RotateX, RotateY); when field_0x8C.field_0xC is not 0, it subtracts
     * that times dt from m_position.y. When bit 0 of field_0x8C.field_0x10 is set it calls
     * fn_80198DD8. Last it passes m_position and m_rotation to the probe when there is one. */
    virtual void fn_80198BE0(float dt);
    virtual void fn_80190F88() {}
    virtual float fn_80190F8C() {
        return field_0x8C.field_0x0;
    }

    /* 0x80 */ Angle3 field_0x80; /* not read in the known code */
    /* 0x8C */ FlyingObjectParams field_0x8C;

  private:
    /* Copying is not recovered: declared private and left undefined. */
    FlyingObject(const FlyingObject &);
    FlyingObject &operator=(const FlyingObject &);
};
CHECK_OFFSETOF(FlyingObject, field_0x80, 0x80);
CHECK_OFFSETOF(FlyingObject, field_0x8C, 0x8C);
CHECK_SIZEOF(FlyingObject, 0xA4);

#endif
