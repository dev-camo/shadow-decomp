#include "Game/MetersToUnits.h"
#include "Game/PlayerShadowWeapon.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerTargetBase.h"
#include "Game/Target.h"
#include "Game/TargetManageTask.h"
#include "Game/LaserReflectEventArgs.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkSphere_80021C04.h"
#include "Game/WeaponGunBase.h"
#include "Game/WeaponLaserBase.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

/* The distance within which a reflected laser looks for a target to turn to (name inferred). */
static const float s_aimRange = MetersToUnits(10.0f);

namespace {

using Player::Shadow::ShadowWeapon;

typedef boost::function1<Weapon::Bullet::BulletPosition, Weapon::Bullet::LaserReflectEventArgs &>
    MotionCallback;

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

/* For a laser, sets the motion callback that a hit calls: the laser rifle's and the splitter's
 * shots bounce off the surface, those of the reflector and the Omochao guns also turn to the
 * nearest target. */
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
            laser->SetMotionCallback(MotionCallback(boost::bind(&ControlGun::Reflect, this, _1)));
            break;
        case Weapon::Kind::Reflector:
        case Weapon::Kind::OmochaoGun01:
        case Weapon::Kind::OmochaoGun02:
            laser->SetMotionCallback(
                MotionCallback(boost::bind(&ControlGun::ReflectToTarget, this, _1)));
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
 * weapon's fn_8005C0D4; while the burst runs and the player's motion allows it, the gun fires (at
 * the player's target when the targeting reports one, announcing the attack to it) unless the
 * status bit Damage or Dead is set, and fn_8005C0CC runs once the trigger is released. FLAG_CANCEL,
 * or a released trigger after a shot, ends the burst and calls fn_8005C0D8. Each shot sets
 * FLAG_FIRED and costs ammunition. */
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
        m_weapon->fn_8005C0D4();
    }

    if (m_owner->m_flags.Test(ShadowWeapon::FLAG_ATTACKING) &&
        m_owner->m_owner->m_motion->IsAimed()) {
        if (m_cooldown == 0.0f && !m_owner->m_owner->m_status.Test(Player::PlayerStatus::Damage) &&
            !m_owner->m_owner->m_status.Test(Player::PlayerStatus::Dead)) {
            AnnounceAttack();
            Player::PlayerTargetBase *targeting = m_owner->m_owner->m_target;
            if (targeting && targeting->HasWeaponTarget()) {
                m_cooldown = m_weapon->ShootAt(m_owner->m_owner->m_velocity,
                                               m_owner->m_owner->m_target->GetAimPosition());
            } else {
                m_cooldown = m_weapon->Shoot(m_owner->m_owner->m_velocity);
            }
        }
        if (!m_owner->m_flags.Test(ShadowWeapon::FLAG_TRIGGER) &&
            !m_owner->m_owner->m_status.Test(Player::PlayerStatus::Damage) &&
            !m_owner->m_owner->m_status.Test(Player::PlayerStatus::Dead)) {
            m_cooldown = m_weapon->fn_8005C0CC(m_owner->m_owner->m_velocity);
        }
    }

    if (m_weapon->GetField0x38()) {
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
        m_weapon->fn_8005C0D8();
    }

    m_owner->AddAmmo(-m_weapon->field_0x38);
    if (!m_owner->HasAmmo()) {
        m_owner->UnkSlot11();
    }
}

/* Sends an AnnounceAttackCommand(player, 4, 4) to the character of the player's current target,
 * when there is one. */
void ControlGun::AnnounceAttack() {
    Player::PlayerTargetBase *targeting = m_owner->m_owner->m_target;
    if (targeting) {
        boost::weak_ptr<Target> target = targeting->GetWeaponTarget();
        if (!target.expired()) {
            boost::weak_ptr<CharInfo> info = target.lock()->m_info;
            if (!info.expired()) {
                info.lock()->ReceiveCommand(new AnnounceAttackCommand(m_owner->m_owner, 4, 4));
            }
        }
    }
}

/* The motion after a hit of a bouncing laser (name inferred): the shot's next motion with the
 * velocity it had before the hit, reflected off the surface when the hit reflects (field_0x35).
 * The reflection keeps the speed only for a unit normal; nothing normalises the hit's normal. */
Weapon::Bullet::BulletPosition ControlGun::Reflect(Weapon::Bullet::LaserReflectEventArgs &hit) {
    Weapon::Bullet::BulletPosition motion(hit.next);
    if (hit.hit.field_0x35) {
        motion.velocity = hit.motion.velocity -
                          hit.hit.field_0xC * Dot(hit.motion.velocity, hit.hit.field_0xC) * 2.0f;
    } else {
        motion.velocity = hit.motion.velocity;
    }
    return motion;
}

/* As Reflect, then turns the motion towards the nearest target (flag 0x800) within s_aimRange of
 * the hit in front of the reflected direction, other than the character that was hit, keeping
 * the motion's speed. */
Weapon::Bullet::BulletPosition
ControlGun::ReflectToTarget(Weapon::Bullet::LaserReflectEventArgs &hit) {
    Weapon::Bullet::BulletPosition motion(hit.next);
    Vector3 direction;
    if (hit.hit.field_0x35) {
        direction = hit.motion.velocity -
                    hit.hit.field_0xC * Dot(hit.motion.velocity, hit.hit.field_0xC) * 2.0f;
    } else {
        direction = hit.motion.velocity;
    }
    direction.Normalize();

    {
        boost::shared_ptr<TargetSearchList> searchList(
            UnkTargetManager_80060058::Instance()->CreateSearchList());
        searchList->KeepFlags(0x800);
        searchList->KeepInCone(hit.hit.field_0x0, direction, 0.0f);
        searchList->ExcludeCharacter(hit.hit.field_0x24);
        searchList->KeepInRange(hit.hit.field_0x0, s_aimRange);
        boost::weak_ptr<Target> nearest = searchList->FindNearest(hit.hit.field_0x0);
        if (!nearest.expired()) {
            boost::shared_ptr<Target> target = nearest.lock();
            UnkSphere_80021C04 sphere;
            sphere.m_center = target->fn_801E73EC(&hit.hit.field_0x0);
            sphere.m_radius = 0.7f;
            DrawDebugSphere(sphere, g_defaultDebugColor);
            direction = target->fn_801E73EC(&hit.hit.field_0x0) - hit.hit.field_0x0;
        }
    }

    float speed = hit.motion.velocity.Length();
    motion.velocity = direction.Normalized() * speed;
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
