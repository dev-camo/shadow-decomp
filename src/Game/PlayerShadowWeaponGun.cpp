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
#include "Game/fn_8005AE20.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

/* The distance within which a reflected laser looks for a target to turn to (name inferred). */
static float s_aimRange = fn_8005AE20(10.0f);

namespace {

typedef boost::function1<Weapon::Bullet::BulletPosition, Weapon::Bullet::LaserReflectEventArgs &>
    MotionCallback;

/* ControlGun (class name from RTTI, @unnamed@PlayerShadowWeaponGun_cpp@::ControlGun): the
 * control object of a held gun (kinds 1 and 6; kind 6 is a laser). Member and method names are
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

/* For a laser (weapon kind 6), sets the motion callback that a hit calls: types 25 and 26 bounce
 * off the surface, types 27, 63 and 64 also turn to the nearest target. */
ControlGun::ControlGun(Player::Shadow::ShadowWeapon *owner,
                       const boost::shared_ptr<Weapon::WeaponBase> &weapon)
    : ControlWeaponBase(owner) {
    m_weapon = boost::dynamic_pointer_cast<Weapon::WeaponGunBase>(weapon);
    m_cooldown = 0.0f;
    m_shots = 0;

    if (m_weapon->field_0x18 == 6) {
        boost::shared_ptr<Weapon::WeaponLaserBase> laser =
            boost::static_pointer_cast<Weapon::WeaponLaserBase>(m_weapon);
        switch (laser->GetField0x14()) {
        case 25:
        case 26:
            laser->SetMotionCallback(MotionCallback(boost::bind(&ControlGun::Reflect, this, _1)));
            break;
        case 27:
        case 63:
        case 64:
            laser->SetMotionCallback(
                MotionCallback(boost::bind(&ControlGun::ReflectToTarget, this, _1)));
            break;
        }
    }

    m_owner->m_owner->field_0xA8.Set(0x41);
}

/* Clears bit 0x41 of the player's bit set and ends a burst left running. */
ControlGun::~ControlGun() {
    m_owner->m_owner->field_0xA8.Reset(0x41);
    if (m_owner->m_flags.Test(2)) {
        if (m_cooldown < 0.0f) {
            m_cooldown = 0.0f;
        }
        m_owner->m_flags.Reset(2);
        m_owner->fn_8023AC40();
    }
}

/* Counts down the cooldown. Flag 0 of the owner (the trigger) starts a burst once the cooldown
 * is over and calls the weapon's fn_8005C0D4; while the burst runs and the player's motion allows
 * it, the gun fires (at the player's target when the targeting reports one, announcing the attack
 * to it) unless bit 0x11 or 0x12 of the player's bit set is set, and fn_8005C0CC runs once the
 * trigger is released. Flag 1, or a released trigger after a shot, ends the burst and calls
 * fn_8005C0D8. Each shot sets flag 3 and costs ammunition. */
void ControlGun::Update(float dt) {
    if (m_cooldown > 0.0f) {
        m_cooldown -= dt;
        if (m_cooldown <= 0.0f) {
            m_cooldown = 0.0f;
        }
    }

    if (m_owner->m_flags.Test(0) && !m_owner->m_flags.Test(2)) {
        if (!m_owner->m_flags.Test(2) && !(m_cooldown > 0.0f)) {
            m_shots = 0;
            m_owner->m_flags.Set(2);
            m_owner->fn_8023ACA4();
        }
        m_weapon->fn_8005C0D4();
    }

    if (m_owner->m_flags.Test(2) && m_owner->m_owner->field_0x230->fn_800AA640()) {
        if (m_cooldown == 0.0f && !fn_8006CD78(m_owner->m_owner->field_0xA8.field_0x0, 0x11) &&
            !fn_8006CD78(m_owner->m_owner->field_0xA8.field_0x0, 0x12)) {
            AnnounceAttack();
            Player::PlayerTargetBase *targeting = m_owner->m_owner->field_0x24C;
            if (targeting && targeting->UnkSlot3()) {
                m_cooldown = m_weapon->ShootAt(m_owner->m_owner->field_0x18,
                                               m_owner->m_owner->field_0x24C->UnkSlot6());
            } else {
                m_cooldown = m_weapon->Shoot(m_owner->m_owner->field_0x18);
            }
        }
        if (!m_owner->m_flags.Test(0) &&
            !fn_8006CD78(m_owner->m_owner->field_0xA8.field_0x0, 0x11) &&
            !fn_8006CD78(m_owner->m_owner->field_0xA8.field_0x0, 0x12)) {
            m_cooldown = m_weapon->fn_8005C0CC(m_owner->m_owner->field_0x18);
        }
    }

    if (m_weapon->GetField0x38()) {
        m_shots++;
        m_owner->m_flags.Set(3);
    }

    if (m_owner->m_flags.Test(1) || (!m_owner->m_flags.Test(0) && m_shots > 0)) {
        if (m_owner->m_flags.Test(2)) {
            if (m_cooldown < 0.0f) {
                m_cooldown = 0.0f;
            }
            m_owner->m_flags.Reset(2);
            m_owner->fn_8023AC40();
        }
        m_weapon->fn_8005C0D8();
    }

    m_owner->AddAmmo(-m_weapon->field_0x38);
    if (!m_owner->fn_8023AAB4()) {
        m_owner->UnkSlot11();
    }
}

/* Sends an AnnounceAttackCommand(player, 4, 4) to the character of the player's current target,
 * when there is one. */
void ControlGun::AnnounceAttack() {
    Player::PlayerTargetBase *targeting = m_owner->m_owner->field_0x24C;
    if (targeting) {
        boost::weak_ptr<Target> target = targeting->UnkSlot7();
        if (!target.expired()) {
            boost::weak_ptr<CharInfo> info = target.lock()->m_info;
            if (!info.expired()) {
                info.lock()->fn_801DC980(new AnnounceAttackCommand(m_owner->m_owner, 4, 4));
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
        motion.velocity =
            hit.motion.velocity -
            hit.hit.field_0xC * fn_8040CF90(hit.motion.velocity, hit.hit.field_0xC) * 2.0f;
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
    Fn8040Vector3 direction;
    if (hit.hit.field_0x35) {
        direction = hit.motion.velocity -
                    hit.hit.field_0xC * fn_8040CF90(hit.motion.velocity, hit.hit.field_0xC) * 2.0f;
    } else {
        direction = hit.motion.velocity;
    }
    fn_8040CE74(&direction);

    {
        boost::shared_ptr<TargetSearchList> searchList(
            UnkTargetManagerSingleton_80060058::Instance()->CreateSearchList());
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
            fn_802E0F3C(&sphere, lbl_805F06D8);
            direction = target->fn_801E73EC(&hit.hit.field_0x0) - hit.hit.field_0x0;
        }
    }

    float speed = fn_8040CF50(hit.motion.velocity);
    motion.velocity = fn_8040CEE8(direction) * speed;
    return motion;
}

} // namespace

/* Makes the control object of a gun (placeholder name, see PlayerShadowWeapon.h). */
Player::Shadow::ControlWeaponBase *
fn_8023BEDC(Player::Shadow::ShadowWeapon *owner,
            const boost::shared_ptr<Weapon::WeaponBase> &weapon) {
    return new ControlGun(owner, weapon);
}
