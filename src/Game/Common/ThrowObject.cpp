/* ThrowObject (class name from RTTI) and ThrowObjectImpl (class name from the RTTI name of its
 * bound callbacks): a task that moves a position under a constant acceleration and sweeps a sphere
 * along each step (described in ThrowObject.h). File name inferred from the class. Method and
 * member names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first).
 *
 * The attack object's two callbacks are boost::function objects built with
 * boost::bind(&ThrowObjectImpl::OnHitBefore, this, _1) and the same for OnHitAfter; their manager,
 * invoker and copy functions come from the boost headers. */
#include "Game/Common/ThrowObject.h"
#include "Game/Weapon/Bullet/BulletUtility.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectUtility.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/NearZero.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Common/TaskManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/CollisionManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

using Effect::System::EffectElement;
using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliManager;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionManager;
using SonicteamUSA::System::Collision::CollisionResultList;

/* Nothing in this file reads this value. That it is a length is inferred: only 0.002 times 10 gives
 * its bits. */
static const float s_unusedValue = MetersToUnits(0.002f);

/* What SweepSphere passes to IsSweepTarget (name inferred). */
struct SweepFilterParam {
    /* 0x0 */ u32 m_flags;
    /* 0x4 */ boost::shared_ptr<CharaColliBase> m_ignored;
};
CHECK_SIZEOF(SweepFilterParam, 0xC);

/* The filter of SweepSphere (name inferred). It rejects the collision object m_ignored. Of the rest
 * it accepts what has no flags at all and what has one of those in m_flags. */
static bool IsSweepTarget(const CollisionFilterRecord *record) {
    const SweepFilterParam *param = reinterpret_cast<const SweepFilterParam *>(record->context);
    /* Read before the tests, as in the original (USA (GUPE8P) 0x8027DCD0). */
    u32 flags = param->m_flags;

    if (param->m_ignored && record->target && param->m_ignored.get() == record->target) {
        return false;
    }
    if (record->flags != 0) {
        return (record->flags & flags) != 0;
    }
    return true;
}

/* Sweeps a sphere of the given radius from position along a copy of move (FindHitsAlongMotion with
 * group and IsSweepTarget, which gets flags and ignored). Afterwards it adds the copy to the
 * sphere's centre and stores the centre in position. When the sweep returns a hit list, it passes
 * attack and the list to RunAttackCallbacks and deletes the list. Returns whether there was a list
 * (name inferred). */
static bool SweepSphere(Vector3 *position, const Vector3 &move, float radius, u32 flags, int group,
                        const boost::shared_ptr<CharaColliBase> &ignored,
                        const boost::shared_ptr<CharaColliAttack> &attack) {
    CollisionManager *collisionManager = CollisionManagerSingleton::Instance();
    Sphere sphere(position, radius);
    Vector3 motion = move;
    SweepFilterParam filterParam;

    filterParam.m_flags = flags;
    filterParam.m_ignored = ignored;

    /* hits is declared before hit; declared after it, the two exchange their registers here. The
     * original declaration order is not known. */
    CollisionResultList *hits;
    bool hit = false;

    hits = collisionManager->FindHitsAlongMotion(
        &sphere, &motion, COLLISION_QUERY_ALL, group, 0, IsSweepTarget,
        reinterpret_cast<std::intptr_t>(&filterParam), false);

    sphere.center += motion;

    if (hits) {
        hit = true;

        CharaColliManager *manager = CharaColliManagerSingleton::Instance();

        manager->RunAttackCallbacks(attack, hits, 0);
        delete hits;
    }

    *position = sphere.center;
    return hit;
}

/* ThrowObjectImpl (class name from the RTTI name of its bound callbacks): the state of a
 * ThrowObject. */
class ThrowObjectImpl {
  public:
    ThrowObjectImpl();
    ~ThrowObjectImpl();

    /* Advances m_position and m_velocity under m_acceleration by dt (IntegrateMotion with a drag of
     * 0), passes the velocity to SetDirection and adds the distance from m_prevPosition to
     * m_position to m_distance. */
    void Advance(float dt);
    /* Stores the pitch and the yaw of direction (ForwardToAngles) in m_rotation's x and y, unless
     * direction's squared length is below 0.0001. */
    void SetDirection(const Vector3 &direction);
    /* Calls SweepSphere from m_prevPosition along the step to m_position, with every flag bit
     * except 0xC0018, the lock of field_0x0, m_attack and m_radius. Only when it returns true,
     * stores the position it gives in m_position and the step divided by dt in m_velocity, and
     * returns true. */
    bool Sweep(float dt);
    /* Stores in m_attack the attack object that Weapon::Bullet::CreateAttack creates for owner with
     * the two callbacks below and a damage of 6. */
    void CreateAttack(const boost::weak_ptr<CharInfo> &owner);

    /* The two callbacks that Weapon::Bullet::CreateAttack gives the attack object. OnHitBefore
     * stores the normalised velocity in the parameter's m_direction and the velocity's length in
     * m_speed. OnHitAfter, when the attack object exists, passes m_defender to its AddHit. */
    void OnHitBefore(AttackCallbackParam &param);
    void OnHitAfter(AttackCallbackParam &param);

    /* Sweep passes its lock to SweepSphere as the collision object to skip. Nothing assigns it
     * (the class is used in this file only), so that lock is always empty. */
    /* 0x00 */ boost::weak_ptr<CharaColliBase> field_0x0;
    /* 0x08 */ boost::shared_ptr<CharaColliAttack> m_attack;
    /* 0x10 */ Vector3 m_position;
    /* 0x1C */ Vector3 m_prevPosition; /* m_position at the end of the previous update */
    /* 0x28 */ Vector3 m_velocity;
    /* 0x34 */ Vector3 m_acceleration;
    /* The effect's rotation argument. SetDirection stores x and y; nothing stores z, and the
     * constructor does not initialise it. */
    /* 0x40 */ Vector3 m_rotation;
    /* 0x4C */ float m_radius;
    /* 0x50 */ float m_range;
    /* 0x54 */ float m_distance; /* the summed step lengths */
    /* 0x58 */ boost::weak_ptr<EffectElement> m_effect;
    /* 0x60 */ boost::weak_ptr<CharInfo> m_owner;
};
CHECK_SIZEOF_GC(ThrowObjectImpl, 0x68);
CHECK_SIZEOF_PS2(ThrowObjectImpl, 0x80);

ThrowObjectImpl::ThrowObjectImpl() {
    m_distance = 0.0f;
}

ThrowObjectImpl::~ThrowObjectImpl() {
    if (m_attack) {
        m_attack.reset();
    }
}

void ThrowObjectImpl::Advance(float dt) {
    IntegrateMotion(&m_position, &m_velocity, &m_acceleration, 0.0f, dt);
    SetDirection(m_velocity);
    m_distance += Distance(m_position, m_prevPosition);
}

void ThrowObjectImpl::SetDirection(const Vector3 &direction) {
    if (!IsNearZero(direction)) {
        Angle2 angles = ForwardToAngles(direction);

        m_rotation.x = angles.x;
        m_rotation.y = angles.y;
    }
}

bool ThrowObjectImpl::Sweep(float dt) {
    Vector3 move = m_position - m_prevPosition;
    Vector3 position = m_prevPosition;

    if (SweepSphere(&position, move, m_radius, ~0xC0018u, 3, field_0x0.lock(), m_attack)) {
        m_position = position;
        m_velocity = move / dt;
        return true;
    }
    return false;
}

void ThrowObjectImpl::CreateAttack(const boost::weak_ptr<CharInfo> &owner) {
    m_attack = Weapon::Bullet::CreateAttack(
        Weapon::Bullet::Side::Player, owner,
        AttackCallback(boost::bind(&ThrowObjectImpl::OnHitBefore, this, _1)),
        AttackCallback(boost::bind(&ThrowObjectImpl::OnHitAfter, this, _1)), 6.0f);
}

void ThrowObjectImpl::OnHitBefore(AttackCallbackParam &param) {
    param.m_direction = m_velocity.Normalized();
    param.m_speed = m_velocity.Length();
}

void ThrowObjectImpl::OnHitAfter(AttackCallbackParam &param) {
    if (m_attack) {
        m_attack->AddHit(param.m_defender);
    }
}

ThrowObject::ThrowObject(const boost::weak_ptr<CharInfo> &owner, const Vector3 &position,
                         const Vector3 &velocity, const Vector3 &acceleration, float radius,
                         float range)
    : Task(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget)), m_impl(new ThrowObjectImpl()) {
    m_name = "ThrowObject";

    m_impl->m_position = m_impl->m_prevPosition = position;
    m_impl->m_velocity = velocity;
    m_impl->m_acceleration = acceleration;
    m_impl->m_radius = radius;
    m_impl->m_range = range;
    m_impl->SetDirection(velocity);

    if (!owner.expired() && owner.lock()->IsPlayerCharacter()) {
        m_impl->CreateAttack(GetExternalOption(owner));
    } else {
        m_impl->CreateAttack(owner);
    }

    m_impl->m_owner = owner;
}

ThrowObject::~ThrowObject() {
    if (!m_impl->m_effect.expired()) {
        m_impl->m_effect.lock()->RequestStop();
        m_impl->m_effect.reset();
    }
}

void ThrowObject::Update(float dt) {
    m_impl->Advance(dt);

    if (m_impl->Sweep(dt)) {
        OnHit();
        Finish();
    }

    if (m_impl->m_distance > m_impl->m_range) {
        OnRangeOver();
        Finish();
    }

    m_impl->m_prevPosition = m_impl->m_position;
}

Vector3 ThrowObject::GetPosition() {
    return m_impl->m_position;
}

void ThrowObject::StartEffect(int id) {
    if (!m_impl->m_effect.expired()) {
        m_impl->m_effect.lock()->RequestStop();
        m_impl->m_effect.reset();
    }

    m_impl->m_effect = LaunchEffectFollowingTransform(EFFECT_LAUNCHER_COMMON, &m_impl->m_position,
                                                      &m_impl->m_rotation, id, 0);
}

void ThrowObject::OnRangeOver() {}

void ThrowObject::OnHit() {}

boost::weak_ptr<CharInfo> ThrowObject::GetOwner() {
    return m_impl->m_owner;
}
