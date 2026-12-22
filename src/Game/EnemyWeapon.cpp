#include "Game/EnemyWeapon.h"
#include "Game/CharInfo.h"
#include "Game/LockonTarget.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerManage.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkWeaponModel_800631FC.h"
#include "Game/WeaponCannonBase.h"
#include "Game/WeaponGunBase.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponLaserBase.h"
#include "Game/WeaponLockonBase.h"
#include "Game/WeaponStickBase.h"
#include "Game/WeaponVacuumBase.h"
#include "Game/fn_80221BA8.h"
#include "Game/UnkManager_80074194.h"

EnemyWeapon::EnemyWeapon(const boost::weak_ptr<CharInfo> &owner, int weaponType)
    : field_0x0(0), m_owner(owner), m_rotation(0.0f, 0.0f, 0.0f), field_0x30(0), field_0x34(0.0f) {
    fn_801AB754(weaponType);
    field_0x2C = 0;
    m_parameters.field_0x24 = 8;
}

EnemyWeapon::~EnemyWeapon() {
    if (m_weapon) {
        m_weapon.reset();
    }
}

void EnemyWeapon::fn_801AB754(int weaponType) {
    if (m_weapon) {
        m_weapon.reset();
    }
    m_weapon = fn_8005BBF4(m_owner, weaponType);
    if (m_weapon && m_weapon->field_0x1C != 0) {
        fn_8006310C(m_weapon->field_0x1C, &m_parameters);
    }
}

void EnemyWeapon::fn_801AB710(Fn8040Matrix34 *matrix) {
    if (matrix != 0) {
        fn_8040FAA0(&m_position, matrix);
        fn_800494F8(&m_rotation, matrix);
    }
}

void EnemyWeapon::fn_801AB650(Fn8040Matrix34 *matrix) {
    if (matrix != 0) {
        fn_8040FAA0(&m_position, matrix);
        Fn8040Vector3 forward(0.0f, 0.0f, -1.0f);
        forward = fn_8040B618(*matrix, forward);
        Fn8040Vector3 up(0.0f, -1.0f, 0.0f);
        up = fn_8040B618(*matrix, up);
        m_rotation = fn_8040F364(forward, up);
    }
}

void EnemyWeapon::fn_801AB590(Fn8040Matrix34 *matrix) {
    if (matrix != 0) {
        fn_8040FAA0(&m_position, matrix);
        Fn8040Vector3 forward(0.0f, 0.0f, -1.0f);
        forward = fn_8040B618(*matrix, forward);
        Fn8040Vector3 up(0.0f, 1.0f, 0.0f);
        up = fn_8040B618(*matrix, up);
        m_rotation = fn_8040F364(forward, up);
    }
}

void EnemyWeapon::fn_801AB4F4(float dt) {
    if (!m_weapon) {
        return;
    }
    switch (m_weapon->GetField0x18()) {
    case 4:
        fn_801AB48C(dt);
        break;
    default:
        m_weapon->fn_8005CFF0(&m_position, &m_rotation);
        m_weapon->Update(dt);
        break;
    }
}

void EnemyWeapon::fn_801AB48C(float dt) {
    m_weapon->fn_8005CFF0(&m_position, &m_rotation);
    m_weapon->Update(dt);
}

void EnemyWeapon::fn_801AB3F0() {
    if (!m_weapon) {
        return;
    }
    switch (m_weapon->GetField0x18()) {
    case 1:
        fn_801AB310();
        break;
    case 2:
        fn_801AB244();
        break;
    case 3:
        fn_801AADC0();
        break;
    case 6:
        fn_801AAC90();
        break;
    }
}

void EnemyWeapon::fn_801AB310() {
    if (field_0x2C + 1 >= lbl_8057D6A0.field_0x88.field_0x8) {
        return;
    }
    field_0x2C = lbl_8057D6A0.field_0x88.field_0x8;
    boost::shared_ptr<Weapon::WeaponGunBase> gun =
        boost::dynamic_pointer_cast<Weapon::WeaponGunBase>(m_weapon);
    if (gun) {
        gun->Shoot(Fn8040Vector3(0.0f, 0.0f, 0.0f));
    }
}

void EnemyWeapon::fn_801AB244() {
    if (field_0x2C + 1 >= lbl_8057D6A0.field_0x88.field_0x8) {
        return;
    }
    field_0x2C = lbl_8057D6A0.field_0x88.field_0x8;
    boost::shared_ptr<Weapon::WeaponCannonBase> cannon =
        boost::dynamic_pointer_cast<Weapon::WeaponCannonBase>(m_weapon);
    if (cannon) {
        cannon->fn_8005E07C();
    }
}

void EnemyWeapon::fn_801AADC0() {
    if (field_0x2C + 1 >= lbl_8057D6A0.field_0x88.field_0x8) {
        return;
    }
    field_0x2C = lbl_8057D6A0.field_0x88.field_0x8;
    boost::shared_ptr<Weapon::WeaponLockonBase> lockon =
        boost::dynamic_pointer_cast<Weapon::WeaponLockonBase>(m_weapon);
    if (lockon) {
        boost::weak_ptr<CharInfo> target =
            fn_800A8B74(UnkManager_80074194::Instance(), lbl_805EE588);
        if (!target.expired()) {
            /* Dereferenced without a null check: the target must not expire between expired()
             * and lock(). */
            boost::shared_ptr<CharInfo> character = target.lock();

            Fn8040Matrix34 matrix;
            fn_8040B6F8(&matrix);
            fn_8040B848(&matrix, m_rotation.y);
            fn_8040B884(&matrix, m_rotation.x);
            fn_8040B80C(&matrix, m_rotation.z);

            /* The squared distance within which the weapon locks on (300 units; name inferred).
             * The original initializes it the first time this block runs (after the frame,
             * cast and target checks), behind a guard byte, which a non-const static gives (a
             * const one is folded). Writing 90000.0f instead of the
             * product gives the same object, so the spelling is inferred. */
            static float s_lockonRangeSquared = 300.0f * 300.0f;
            Fn8040Vector3 forward(fn_8040B67C(matrix, Fn8040Vector3(0.0f, 0.0f, 1.0f)));
            Fn8040Vector3 toTarget(character->m_position - m_position);
            float distanceSquared = fn_8040CF2C(toTarget);
            fn_8040CE74(&toTarget);
            /* Within range and less than 30 degrees off the weapon's forward axis. */
            if (distanceSquared < s_lockonRangeSquared &&
                fn_8040CF90(toTarget, forward) > 0.86603f) {
                boost::shared_ptr<Weapon::LockonTarget> lockonTarget =
                    boost::shared_ptr<Weapon::LockonTarget>(new Weapon::LockonTarget());
                if (lockonTarget) {
                    boost::shared_ptr<Player::PlayerBase> player =
                        boost::dynamic_pointer_cast<Player::PlayerBase>(character);
                    if (player && player->field_0x24C != 0) {
                        lockonTarget->fn_80061054(player->field_0x24C->fn_80206574());
                        lockonTarget->fn_80060F70();
                    }
                }
                lockon->fn_80276BB4();
                lockon->fn_80276BE4(lockonTarget, 1);
            } else {
                lockon->fn_80276BE4(boost::shared_ptr<Weapon::LockonTarget>(), 1);
            }
        }
    }
}

void EnemyWeapon::fn_801AAC90() {
    if (field_0x2C + 1 >= lbl_8057D6A0.field_0x88.field_0x8) {
        return;
    }
    field_0x2C = lbl_8057D6A0.field_0x88.field_0x8;
    boost::shared_ptr<Weapon::WeaponLaserBase> laser =
        boost::dynamic_pointer_cast<Weapon::WeaponLaserBase>(m_weapon);
    if (laser) {
        laser->Shoot(Fn8040Vector3(0.0f, 0.0f, 0.0f));
    }
}

bool EnemyWeapon::fn_801AAC68() {
    if (m_weapon && m_weapon->field_0x18 == 5) {
        return true;
    }
    return false;
}

bool EnemyWeapon::fn_801AAC40() {
    if (m_weapon && m_weapon->field_0x18 == 4) {
        return true;
    }
    return false;
}

void EnemyWeapon::fn_801AABD4() {
    boost::shared_ptr<Weapon::WeaponStickBase> stick =
        boost::dynamic_pointer_cast<Weapon::WeaponStickBase>(m_weapon);
    if (stick) {
        stick->StartAttack();
    }
}

void EnemyWeapon::fn_801AAB68() {
    boost::shared_ptr<Weapon::WeaponStickBase> stick =
        boost::dynamic_pointer_cast<Weapon::WeaponStickBase>(m_weapon);
    if (stick) {
        stick->EndAttack();
    }
}

bool EnemyWeapon::fn_801AAA54() {
    boost::shared_ptr<Weapon::WeaponStickBase> stick =
        boost::dynamic_pointer_cast<Weapon::WeaponStickBase>(m_weapon);
    if (stick) {
        return stick->IsAttacking();
    }
    return false;
}

void EnemyWeapon::fn_801AA9E8() {
    boost::shared_ptr<Weapon::WeaponVacuumBase> vacuum =
        boost::dynamic_pointer_cast<Weapon::WeaponVacuumBase>(m_weapon);
    if (vacuum) {
        vacuum->fn_80239CEC();
    }
}

void EnemyWeapon::fn_801AA8EC() {
    boost::shared_ptr<Weapon::WeaponVacuumBase> vacuum =
        boost::dynamic_pointer_cast<Weapon::WeaponVacuumBase>(m_weapon);
    if (vacuum) {
        vacuum->fn_80239CAC();
    }
}

void EnemyWeapon::fn_801AA8E4(float value) {
    m_parameters.SetAlpha(value);
}

void EnemyWeapon::fn_801AA8A0(const Fn8040Vector3 &offset) {
    if (m_weapon) {
        fn_80221BA8(m_position, m_rotation, offset, m_weapon->field_0x14, -1);
    }
}

void EnemyWeapon::fn_801AA868() {
    if (m_weapon) {
        m_weapon->fn_8005CF64();
    }
}

void EnemyWeapon::fn_801AA830() {
    if (m_weapon) {
        m_weapon->fn_8005CF38();
    }
}
