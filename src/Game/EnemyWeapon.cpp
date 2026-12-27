#include "Game/EnemyWeapon.h"
#include "Game/CharInfo.h"
#include "Game/LockonTarget.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerManage.h"
#include "Game/GameState.h"
#include "Game/WeaponModel.h"
#include "Game/WeaponCannonBase.h"
#include "Game/WeaponGunBase.h"
#include "Game/Weapon.h"
#include "Game/WeaponLaserBase.h"
#include "Game/WeaponLockonBase.h"
#include "Game/WeaponStickBase.h"
#include "Game/WeaponVacuumBase.h"
#include "Game/ScatteringWeapon.h"
#include "Game/PlayerManager.h"

EnemyWeapon::EnemyWeapon(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id weaponKind)
    : field_0x0(0), m_owner(owner), field_0x30(0), field_0x34(0.0f) {
    //! @bug A vacuum can make the enemy drop its weapon before the first display update.
    //! The item can inherit the position of a previous weapon. Portable builds start at zero.
#ifndef SHADOW_MATCHING
    m_position.Clear();
#endif
    fn_801AB754(weaponKind);
    field_0x2C = 0;
    m_materialParam.lightNum = 8;
}

EnemyWeapon::~EnemyWeapon() {
    if (m_weapon) {
        m_weapon.reset();
    }
}

void EnemyWeapon::fn_801AB754(Weapon::Kind::Id weaponKind) {
    if (m_weapon) {
        m_weapon.reset();
    }
    m_weapon = Weapon::CreateWeapon(m_owner, weaponKind);
    if (m_weapon && m_weapon->field_0x1C != 0) {
        m_weapon->field_0x1C->SetMaterialParam(&m_materialParam);
    }
}

void EnemyWeapon::fn_801AB710(Matrix34 *matrix) {
    if (matrix != 0) {
        GetTranslation(&m_position, matrix);
        GetRotZXY(&m_rotation, matrix);
    }
}

void EnemyWeapon::fn_801AB650(Matrix34 *matrix) {
    if (matrix != 0) {
        GetTranslation(&m_position, matrix);
        Vector3 forward(0.0f, 0.0f, -1.0f);
        forward = matrix->TransformDirection(forward);
        Vector3 up(0.0f, -1.0f, 0.0f);
        up = matrix->TransformDirection(up);
        m_rotation = ForwardUpToRotationZXY(forward, up);
    }
}

void EnemyWeapon::fn_801AB590(Matrix34 *matrix) {
    if (matrix != 0) {
        GetTranslation(&m_position, matrix);
        Vector3 forward(0.0f, 0.0f, -1.0f);
        forward = matrix->TransformDirection(forward);
        Vector3 up(0.0f, 1.0f, 0.0f);
        up = matrix->TransformDirection(up);
        m_rotation = ForwardUpToRotationZXY(forward, up);
    }
}

void EnemyWeapon::fn_801AB4F4(float dt) {
    if (!m_weapon) {
        return;
    }
    switch (m_weapon->GetType()) {
    case Weapon::Type::Vacuum:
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
    switch (m_weapon->GetType()) {
    case Weapon::Type::Gun:
        fn_801AB310();
        break;
    case Weapon::Type::Cannon:
        fn_801AB244();
        break;
    case Weapon::Type::Lockon:
        fn_801AADC0();
        break;
    case Weapon::Type::Laser:
        fn_801AAC90();
        break;
    }
}

void EnemyWeapon::fn_801AB310() {
    if (field_0x2C + 1 >= g_gameState.clock.stageFrameCount) {
        return;
    }
    field_0x2C = g_gameState.clock.stageFrameCount;
    boost::shared_ptr<Weapon::WeaponGunBase> gun =
        boost::dynamic_pointer_cast<Weapon::WeaponGunBase>(m_weapon);
    if (gun) {
        gun->Shoot(Vector3(0.0f, 0.0f, 0.0f));
    }
}

void EnemyWeapon::fn_801AB244() {
    if (field_0x2C + 1 >= g_gameState.clock.stageFrameCount) {
        return;
    }
    field_0x2C = g_gameState.clock.stageFrameCount;
    boost::shared_ptr<Weapon::WeaponCannonBase> cannon =
        boost::dynamic_pointer_cast<Weapon::WeaponCannonBase>(m_weapon);
    if (cannon) {
        cannon->fn_8005E07C();
    }
}

void EnemyWeapon::fn_801AADC0() {
    if (field_0x2C + 1 >= g_gameState.clock.stageFrameCount) {
        return;
    }
    field_0x2C = g_gameState.clock.stageFrameCount;
    boost::shared_ptr<Weapon::WeaponLockonBase> lockon =
        boost::dynamic_pointer_cast<Weapon::WeaponLockonBase>(m_weapon);
    if (lockon) {
        boost::weak_ptr<CharInfo> target = PlayerManager::Instance()->GetPlayer(g_player1Id);
        if (!target.expired()) {
            /* Dereferenced without a null check: the target must not expire between expired()
             * and lock(). */
            boost::shared_ptr<CharInfo> character = target.lock();

            Matrix34 matrix;
            matrix.SetIdentity();
            matrix.RotateY(m_rotation.y);
            matrix.RotateX(m_rotation.x);
            matrix.RotateZ(m_rotation.z);

            /* The squared distance within which the weapon locks on (300 units; name inferred).
             * The original initializes it the first time this block runs (after the frame,
             * cast and target checks), behind a guard byte, which a non-const static gives (a
             * const one is folded). Writing 90000.0f instead of the
             * product gives the same object, so the spelling is inferred. */
            static float s_lockonRangeSquared = 300.0f * 300.0f;
            Vector3 forward(matrix * Vector3(0.0f, 0.0f, 1.0f));
            Vector3 toTarget(character->m_position - m_position);
            float distanceSquared = toTarget.LengthSquared();
            toTarget.Normalize();
            /* Within range and less than 30 degrees off the weapon's forward axis. */
            if (distanceSquared < s_lockonRangeSquared && Dot(toTarget, forward) > 0.86603f) {
                boost::shared_ptr<Weapon::LockonTarget> lockonTarget =
                    boost::shared_ptr<Weapon::LockonTarget>(new Weapon::LockonTarget());
                if (lockonTarget) {
                    boost::shared_ptr<Player::PlayerBase> player =
                        boost::dynamic_pointer_cast<Player::PlayerBase>(character);
                    if (player && player->m_target != 0) {
                        lockonTarget->SetTarget(player->m_target->GetTarget());
                        lockonTarget->CreateMark();
                    }
                }
                lockon->OnLockon();
                lockon->OnFire(lockonTarget, 1);
            } else {
                lockon->OnFire(boost::shared_ptr<Weapon::LockonTarget>(), 1);
            }
        }
    }
}

void EnemyWeapon::fn_801AAC90() {
    if (field_0x2C + 1 >= g_gameState.clock.stageFrameCount) {
        return;
    }
    field_0x2C = g_gameState.clock.stageFrameCount;
    boost::shared_ptr<Weapon::WeaponLaserBase> laser =
        boost::dynamic_pointer_cast<Weapon::WeaponLaserBase>(m_weapon);
    if (laser) {
        laser->Shoot(Vector3(0.0f, 0.0f, 0.0f));
    }
}

bool EnemyWeapon::fn_801AAC68() {
    if (m_weapon && m_weapon->m_type == Weapon::Type::Stick) {
        return true;
    }
    return false;
}

bool EnemyWeapon::fn_801AAC40() {
    if (m_weapon && m_weapon->m_type == Weapon::Type::Vacuum) {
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
        vacuum->StartVacuum();
    }
}

void EnemyWeapon::fn_801AA8EC() {
    boost::shared_ptr<Weapon::WeaponVacuumBase> vacuum =
        boost::dynamic_pointer_cast<Weapon::WeaponVacuumBase>(m_weapon);
    if (vacuum) {
        vacuum->StopVacuum();
    }
}

void EnemyWeapon::fn_801AA8E4(float value) {
    m_materialParam.SetAlpha(value);
}

void EnemyWeapon::fn_801AA8A0(const Vector3 &offset) {
    if (m_weapon) {
        SpawnScatteringWeapon(m_position, m_rotation, offset, m_weapon->m_kind, -1);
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
