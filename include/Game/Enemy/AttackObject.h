#ifndef GAME_ENEMY_ATTACKOBJECT_H
#define GAME_ENEMY_ATTACKOBJECT_H

#include "Game/Common/AttackLevel.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Collision/RangeDesc.h"
#include "Game/Math/RotateOrder.h"
#include "Game/Math/Geometry.h"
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

/* AttackObject and FlyingObject are named in RTTI. The other names here are inferred.
 * The air cutter copies the attack parameters at launch, so the next shot can reuse the
 * same block. The copy constructor is at 0x801997F0 in USA (GUPE8P). */
struct AttackObjectParams {
    // The caller copies both position and rotation for this constructor (USA 0x801910D4).
    AttackObjectParams(float lifetime, SonicteamUSA::System::Range::RangeDesc *ranges,
                       RotateOrder rotateOrder, int cullingGroup, float damage,
                       AttackLevel strength, int kindFlags, AttackLevel defense, Vector3 position,
                       Angle3 rotation) {
        this->lifetime = lifetime;
        this->ranges = ranges;
        this->rotateOrder = rotateOrder;
        this->cullingGroup = cullingGroup;
        this->damage = damage;
        this->strength = strength;
        this->kindFlags = kindFlags;
        this->defense = defense;
        this->position = position;
        this->rotation = rotation;
    }

    /* 0x00 */ float lifetime; // A negative value gives the attack 1/60 second.
    /* 0x04 */ SonicteamUSA::System::Range::RangeDesc *ranges;
    /* 0x08 */ RotateOrder rotateOrder;
    /* 0x0C */ int cullingGroup;
    /* 0x10 */ float damage;
    /* 0x14 */ AttackLevel strength;
    /* 0x18 */ int kindFlags;
    /* 0x1C */ AttackLevel defense; // Level 6 skips the damage callback.
    /* 0x20 */ Vector3 position;
    /* 0x2C */ Angle3 rotation;
};
CHECK_OFFSETOF(AttackObjectParams, ranges, 0x04);
CHECK_OFFSETOF(AttackObjectParams, damage, 0x10);
CHECK_OFFSETOF(AttackObjectParams, defense, 0x1C);
CHECK_OFFSETOF(AttackObjectParams, position, 0x20);
CHECK_OFFSETOF_GC(AttackObjectParams, rotation, 0x2C);
CHECK_SIZEOF_GC(AttackObjectParams, 0x38);

class AttackObject {
  public:
    // A null range list skips collision setup. The collision object has no character owner.
    AttackObject(const AttackObjectParams &params);
    virtual ~AttackObject();

    // When time runs out, the air cutter completes the current move before ending its task.
    virtual void MarkFinished() {
        m_finished = true;
    }
    virtual bool IsFinished() {
        return m_finished;
    }

    // OnHitBefore directs the hit away from the attack's position. OnDamage blocks incoming hits.
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* Tests the segment from m_previousPosition to m_position. The North American Xbox
     * release returns a byte from both the check and OnHitLand (0x14D7A2 and 0x13D2C5).
     * Both bool return types are inferred from the hit and miss paths. */
    virtual bool CheckLandCollision();
    virtual void UpdateLifetime();
    virtual void FinishAttack();

    virtual void OnHitTarget(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
        FinishAttack();
    }
    virtual void OnHitByAttack(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
        FinishAttack();
    }
    virtual bool OnHitLand(SonicteamUSA::System::Collision::CollisionDetail *detail,
                           u32 rangeFlags) {
        FinishAttack();
        return true;
    }
    virtual void Move(float dt) = 0;

    void ReleaseCollision();

    /* 0x04 */ Vector3 m_position;
    /* 0x10 */ Vector3 m_previousPosition;
    /* 0x1C */ Angle3 m_rotation;
    /* 0x28 */ Angle3 field_0x28; // Move leaves this copy of the launch rotation alone.
    /* 0x34 */ AttackObjectParams m_params;
    /* 0x6C */ float m_elapsedTime;
    /* 0x70 */ bool m_finished;
    /* 0x71 */ u8 field_0x71;
    /* 0x72 */ u8 field_0x72;
    /* 0x74 */ int field_0x74;
    /* 0x78 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;

  private:
    /* Reconstruction safeguard: the collision object's attack object keeps callbacks bound to this
     * object's address, so copying is declared private and left undefined. */
    AttackObject(const AttackObject &);
    AttackObject &operator=(const AttackObject &);
};
CHECK_OFFSETOF_GC(AttackObject, m_position, 0x04);
CHECK_OFFSETOF_GC(AttackObject, m_previousPosition, 0x10);
CHECK_OFFSETOF_GC(AttackObject, m_rotation, 0x1C);
CHECK_OFFSETOF_GC(AttackObject, field_0x28, 0x28);
CHECK_OFFSETOF_GC(AttackObject, m_params, 0x34);
CHECK_OFFSETOF_GC(AttackObject, m_elapsedTime, 0x6C);
CHECK_OFFSETOF_GC(AttackObject, m_finished, 0x70);
CHECK_OFFSETOF_GC(AttackObject, field_0x71, 0x71);
CHECK_OFFSETOF_GC(AttackObject, field_0x72, 0x72);
CHECK_OFFSETOF_GC(AttackObject, field_0x74, 0x74);
CHECK_OFFSETOF_GC(AttackObject, m_colli, 0x78);
CHECK_SIZEOF_GC(AttackObject, 0x80);

struct FlyingObjectParams {
    enum Flags { CHECK_LAND = 1 };

    /* 0x00 */ float speed;
    /* 0x04 */ u8 field_0x4[0xC - 0x4];
    /* 0x0C */ float fallSpeed; // Subtracted along world Y after moving along local -Z.
    /* 0x10 */ Flags flags;
    /* 0x14 */ int field_0x14; // A negative value skips BeforeMove.
};
CHECK_OFFSETOF(FlyingObjectParams, fallSpeed, 0xC);
CHECK_OFFSETOF(FlyingObjectParams, flags, 0x10);
CHECK_OFFSETOF(FlyingObjectParams, field_0x14, 0x14);
CHECK_SIZEOF(FlyingObjectParams, 0x18);

class FlyingObject : public AttackObject {
  public:
    /* BkWingLargeAirCutter calls this constructor at USA 0x80190E50. The PS2 release
     * (SLUS-21261) calls the Angle3 constructor for field_0x80 at 0x420FCC. */
    FlyingObject(const FlyingObjectParams &params, const AttackObjectParams &attack)
        : AttackObject(attack), m_flight(params) {}

    virtual void Move(float dt);
    virtual void BeforeMove() {}
    virtual float GetSpeed() {
        return m_flight.speed;
    }

    /* 0x80 */ Angle3 field_0x80; // No known reads.
    /* 0x8C */ FlyingObjectParams m_flight;

  private:
    /* Copying is not recovered: declared private and left undefined. */
    FlyingObject(const FlyingObject &);
    FlyingObject &operator=(const FlyingObject &);
};
CHECK_OFFSETOF_GC(FlyingObject, field_0x80, 0x80);
CHECK_OFFSETOF_GC(FlyingObject, m_flight, 0x8C);
CHECK_SIZEOF_GC(FlyingObject, 0xA4);

#endif
