#include "Game/Math/MetersToUnits.h"
#include "Game/Player/PlayerShadowWeapon.h"
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerTargetBase.h"
#include "Game/Common/Target.h"
#include "Game/Common/TargetManageTask.h"
#include "Game/Player/LaserReflectEventArgs.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Weapon/WeaponGunBase.h"
#include "Game/Weapon/WeaponLaserBase.h"
#include "Game/Math/Geometry.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using Sonicteam::System::Geometry::Sphere;

/* The distance within which a reflected laser looks for a target to turn to (name inferred). */
static const float s_aimRange = MetersToUnits(10.0f);

namespace {

using Player::Shadow::ShadowWeapon;

/* ControlGun (class name from RTTI, @unnamed@PlayerShadowWeaponGun_cpp@::ControlGun): the
 * control object of a held gun (types Gun and Laser). Member and method names are
 * inferred. */
class ControlGun : public Player::Shadow::ControlWeaponBase {
  public:
    ControlGun(Player::Shadow::ShadowWeapon *owner,
               const boost::shared_ptr<Weapon::WeaponBase> &weapon);
    virtual ~ControlGun();
    virtual void Update(float dt);

  private:
    void AnnounceAttack();
    Weapon::Bullet::BulletPosition Reflect(Weapon::Bullet::LaserReflectEventArgs &hit);
    Weapon::Bullet::BulletPosition ReflectToTarget(Weapon::Bullet::LaserReflectEventArgs &hit);

    /* 0x08 */ boost::shared_ptr<Weapon::WeaponGunBase> m_weapon;
    /* 0x10 */ float m_cooldown; /* seconds before the next shot */
    /* 0x14 */ int m_shots;      /* shots fired since the trigger was pressed */
};

/* For a laser, sets the function that gives a bullet its new motion after a hit: those of the laser
 * rifle and the splitter bounce off the surface, those of the reflector and the Omochao guns also
 * turn to the nearest target. */
ControlGun::ControlGun(Player::Shadow::ShadowWeapon *owner,
                       const boost::shared_ptr<Weapon::WeaponBase> &weapon)
    : ControlWeaponBase(owner) {
    m_weapon = boost::dynamic_pointer_cast<Weapon::WeaponGunBase>(weapon);
    m_cooldown = 0.0f;
    m_shots = 0;

    if (m_weapon->m_type == Weapon::Type::Laser) {
        boost::shared_ptr<Weapon::WeaponLaserBase> laser =
            boost::static_pointer_cast<Weapon::WeaponLaserBase>(m_weapon);
        switch (laser->GetKind()) {
        case Weapon::Kind::LaserRifle:
        case Weapon::Kind::Splitter:
            laser->SetReflectCallback(
                LaserReflectCallback(boost::bind(&ControlGun::Reflect, this, _1)));
            break;
        case Weapon::Kind::Reflector:
        case Weapon::Kind::OmochaoGun01:
        case Weapon::Kind::OmochaoGun02:
            laser->SetReflectCallback(
                LaserReflectCallback(boost::bind(&ControlGun::ReflectToTarget, this, _1)));
            break;
        }
    }

    m_owner->m_owner->m_status.Set(Player::PlayerStatus::SearchWeaponTarget);
}

/* Clears the status bit SearchWeaponTarget and ends a burst left running. */
ControlGun::~ControlGun() {
    m_owner->m_owner->m_status.Reset(Player::PlayerStatus::SearchWeaponTarget);
    if (m_owner->m_flags.Test(ShadowWeapon::FLAG_ATTACKING)) {
        if (m_cooldown < 0.0f) {
            m_cooldown = 0.0f;
        }
        m_owner->m_flags.Reset(ShadowWeapon::FLAG_ATTACKING);
        m_owner->DisableWeaponIK();
    }
}

/* Counts down the cooldown. FLAG_TRIGGER starts a burst once the cooldown is over and calls the
 * weapon's StartCharge; while the burst runs and the player's motion allows it, the gun fires (at
 * the player's target when the targeting reports one, announcing the attack to it) unless the
 * status bit Damage or Dead is set, and ShootCharged runs once the trigger is released.
 * FLAG_CANCEL, or a released trigger after a shot, ends the burst and calls StopCharge. Each shot
 * sets FLAG_FIRED and costs ammunition. */
void ControlGun::Update(float dt) {
    if (m_cooldown > 0.0f) {
        m_cooldown -= dt;
        if (m_cooldown <= 0.0f) {
            m_cooldown = 0.0f;
        }
    }

    if (m_owner->m_flags.Test(ShadowWeapon::FLAG_TRIGGER) &&
        !m_owner->m_flags.Test(ShadowWeapon::FLAG_ATTACKING)) {
        if (!m_owner->m_flags.Test(ShadowWeapon::FLAG_ATTACKING) && !(m_cooldown > 0.0f)) {
            m_shots = 0;
            m_owner->m_flags.Set(ShadowWeapon::FLAG_ATTACKING);
            m_owner->EnableWeaponIK();
        }
        m_weapon->StartCharge();
    }

    if (m_owner->m_flags.Test(ShadowWeapon::FLAG_ATTACKING) &&
        m_owner->m_owner->m_motion->IsAimed()) {
        if (m_cooldown == 0.0f && !m_owner->m_owner->m_status.Test(Player::PlayerStatus::Damage) &&
            !m_owner->m_owner->m_status.Test(Player::PlayerStatus::Dead)) {
            AnnounceAttack();
            Player::PlayerTargetBase *targeting = m_owner->m_owner->m_target;
            if (targeting && targeting->HasWeaponTarget()) {
                m_cooldown = m_weapon->Shoot(m_owner->m_owner->m_velocity,
                                             m_owner->m_owner->m_target->GetAimPosition());
            } else {
                m_cooldown = m_weapon->Shoot(m_owner->m_owner->m_velocity);
            }
        }
        if (!m_owner->m_flags.Test(ShadowWeapon::FLAG_TRIGGER) &&
            !m_owner->m_owner->m_status.Test(Player::PlayerStatus::Damage) &&
            !m_owner->m_owner->m_status.Test(Player::PlayerStatus::Dead)) {
            m_cooldown = m_weapon->ShootCharged(m_owner->m_owner->m_velocity);
        }
    }

    if (m_weapon->GetFiredCount()) {
        m_shots++;
        m_owner->m_flags.Set(ShadowWeapon::FLAG_FIRED);
    }

    if (m_owner->m_flags.Test(ShadowWeapon::FLAG_CANCEL) ||
        (!m_owner->m_flags.Test(ShadowWeapon::FLAG_TRIGGER) && m_shots > 0)) {
        if (m_owner->m_flags.Test(ShadowWeapon::FLAG_ATTACKING)) {
            if (m_cooldown < 0.0f) {
                m_cooldown = 0.0f;
            }
            m_owner->m_flags.Reset(ShadowWeapon::FLAG_ATTACKING);
            m_owner->DisableWeaponIK();
        }
        m_weapon->StopCharge();
    }

    m_owner->AddAmmo(-m_weapon->GetFiredCount());
    if (!m_owner->HasAmmo()) {
        m_owner->CastWeapon();
        return;
    }
}

/* Tells the character of the player's current target, when there is one, that the player shoots at
 * it (AnnounceAttackCommand). */
void ControlGun::AnnounceAttack() {
    Player::PlayerTargetBase *targeting = m_owner->m_owner->m_target;
    if (targeting) {
        boost::weak_ptr<Target> target = targeting->GetWeaponTarget();
        if (!target.expired()) {
            boost::weak_ptr<CharInfo> info = target.lock()->GetInfo();
            if (!info.expired()) {
                info.lock()->ReceiveCommand(new AnnounceAttackCommand(
                    m_owner->m_owner, AnnounceAttackCommand::KIND_GUN, 4));
            }
        }
    }
}

/* The motion after a hit of a bouncing laser (name inferred): the shot's next motion with the
 * velocity it had before the hit, reflected when a surface was hit (m_isSurface). The reflection
 * keeps the speed only for a unit normal; nothing normalises the hit's normal. */
Weapon::Bullet::BulletPosition ControlGun::Reflect(Weapon::Bullet::LaserReflectEventArgs &hit) {
    Weapon::Bullet::BulletPosition motion(hit.next);
    const Weapon::Bullet::BulletPosition &before = hit.motion;
    if (hit.hit.m_isSurface) {
        motion.velocity =
            before.velocity - hit.hit.m_normal * Dot(before.velocity, hit.hit.m_normal) * 2.0f;
    } else {
        motion.velocity = before.velocity;
    }
    return motion;
}

/* As Reflect, then turns the motion towards the nearest target (flag 0x800) within s_aimRange of
 * the hit in front of the reflected direction, other than the character that was hit, keeping
 * the motion's speed. */
Weapon::Bullet::BulletPosition
ControlGun::ReflectToTarget(Weapon::Bullet::LaserReflectEventArgs &hit) {
    Weapon::Bullet::BulletPosition motion(hit.next);
    const Weapon::Bullet::BulletPosition &before = hit.motion;
    Vector3 direction;
    if (hit.hit.m_isSurface) {
        direction =
            before.velocity - hit.hit.m_normal * Dot(before.velocity, hit.hit.m_normal) * 2.0f;
    } else {
        direction = before.velocity;
    }
    direction.Normalize();

    {
        boost::shared_ptr<TargetSearchList> searchList(
            TargetManager::Instance()->CreateSearchList());
        searchList->KeepFlags(Target::Status::Weapon);
        searchList->KeepInCone(hit.hit.m_position, direction, 0.0f);
        searchList->ExcludeCharacter(hit.hit.m_charInfo);
        searchList->KeepInRange(hit.hit.m_position, s_aimRange);
        boost::weak_ptr<Target> nearest = searchList->FindNearest(hit.hit.m_position);
        if (!nearest.expired()) {
            boost::shared_ptr<Target> target = nearest.lock();
            Sphere sphere;
            sphere.center = target->GetClosestPoint(&hit.hit.m_position);
            sphere.radius = 0.7f;
            DrawDebugSphere(sphere, g_defaultDebugColor);
            direction = target->GetClosestPoint(&hit.hit.m_position) - hit.hit.m_position;
        }
    }

    motion.velocity = direction.Normalized() * before.velocity.Length();
    return motion;
}

} // namespace

namespace Player {
namespace Shadow {

/* Makes the control object of a gun (name inferred; see PlayerShadowWeapon.h). */
ControlWeaponBase *CreateControlGun(ShadowWeapon *owner,
                                    const boost::shared_ptr<Weapon::WeaponBase> &weapon) {
    return new ControlGun(owner, weapon);
}

} // namespace Shadow
} // namespace Player
