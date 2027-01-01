#include "Game/Enemy/EnemyWeapon.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/LockonTarget.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerManage.h"
#include "Game/GameState/GameState.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/WeaponCannonBase.h"
#include "Game/Weapon/WeaponGunBase.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Weapon/WeaponLaserBase.h"
#include "Game/Weapon/WeaponLockonBase.h"
#include "Game/Weapon/WeaponStickBase.h"
#include "Game/Weapon/WeaponVacuumBase.h"
#include "Game/Gadget/Common/ScatteringWeapon.h"
#include "Game/Player/PlayerManager.h"

EnemyWeapon::EnemyWeapon(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id weaponKind)
    : m_aimAtPlayer(false), m_owner(owner), field_0x30(0), field_0x34(0.0f) {
    //! @bug A vacuum can make the enemy drop its weapon before the first display update.
    //! The item can inherit the position of a previous weapon. Portable builds start at zero.
#ifndef SHADOW_MATCHING
    m_position.Clear();
#endif
    SetWeapon(weaponKind);
    m_lastShotAttemptFrame = 0;
    m_materialParam.lightNum = 8;
}

EnemyWeapon::~EnemyWeapon() {
    if (m_weapon) {
        m_weapon.reset();
    }
}

void EnemyWeapon::SetWeapon(Weapon::Kind::Id weaponKind) {
    if (m_weapon) {
        m_weapon.reset();
    }
    m_weapon = Weapon::CreateWeapon(m_owner, weaponKind);
    if (m_weapon && m_weapon->m_model) {
        m_weapon->m_model->SetMaterialParam(&m_materialParam);
    }
}

void EnemyWeapon::SetPoseFromMatrix(const Matrix34 *matrix) {
    if (matrix) {
        GetTranslation(&m_position, matrix);
        GetRotZXY(&m_rotation, matrix);
    }
}

void EnemyWeapon::SetInvertedMountPose(const Matrix34 *matrix) {
    if (matrix) {
        GetTranslation(&m_position, matrix);
        Vector3 forward(0.0f, 0.0f, -1.0f);
        forward = matrix->TransformDirection(forward);
        Vector3 up(0.0f, -1.0f, 0.0f);
        up = matrix->TransformDirection(up);
        m_rotation = ForwardUpToRotationZXY(forward, up);
    }
}

void EnemyWeapon::SetMountPose(const Matrix34 *matrix) {
    if (matrix) {
        GetTranslation(&m_position, matrix);
        Vector3 forward(0.0f, 0.0f, -1.0f);
        forward = matrix->TransformDirection(forward);
        Vector3 up(0.0f, 1.0f, 0.0f);
        up = matrix->TransformDirection(up);
        m_rotation = ForwardUpToRotationZXY(forward, up);
    }
}

void EnemyWeapon::Update(float dt) {
    if (m_weapon) {
        switch (m_weapon->GetType()) {
        case Weapon::Type::Vacuum:
            UpdateVacuum(dt);
            break;
        default:
            m_weapon->SetTransform(&m_position, &m_rotation);
            m_weapon->Update(dt);
            break;
        }
    }
}

void EnemyWeapon::UpdateVacuum(float dt) {
    m_weapon->SetTransform(&m_position, &m_rotation);
    m_weapon->Update(dt);
}

void EnemyWeapon::Shoot() {
    if (m_weapon) {
        switch (m_weapon->GetType()) {
        case Weapon::Type::Gun:
            ShootGun();
            break;
        case Weapon::Type::Cannon:
            ShootCannon();
            break;
        case Weapon::Type::Lockon:
            ShootLockon();
            break;
        case Weapon::Type::Laser:
            ShootLaser();
            break;
        }
    }
}

void EnemyWeapon::ShootGun() {
    const u32 frame = g_gameState.clock.stageFrameCount;
    if (!CanShootOnFrame(frame)) {
        return;
    }
    m_lastShotAttemptFrame = frame;

    boost::shared_ptr<Weapon::WeaponGunBase> gun =
        boost::dynamic_pointer_cast<Weapon::WeaponGunBase>(m_weapon);
    if (gun) {
        gun->Shoot(Vector3(0.0f, 0.0f, 0.0f));
    }
}

void EnemyWeapon::ShootCannon() {
    const u32 frame = g_gameState.clock.stageFrameCount;
    if (!CanShootOnFrame(frame)) {
        return;
    }
    m_lastShotAttemptFrame = frame;

    boost::shared_ptr<Weapon::WeaponCannonBase> cannon =
        boost::dynamic_pointer_cast<Weapon::WeaponCannonBase>(m_weapon);
    if (cannon) {
        cannon->Shoot();
    }
}

void EnemyWeapon::ShootLockon() {
    const u32 frame = g_gameState.clock.stageFrameCount;
    if (!CanShootOnFrame(frame)) {
        return;
    }
    m_lastShotAttemptFrame = frame;

    boost::shared_ptr<Weapon::WeaponLockonBase> lockon =
        boost::dynamic_pointer_cast<Weapon::WeaponLockonBase>(m_weapon);
    if (lockon) {
        boost::weak_ptr<CharInfo> target = PlayerManager::Instance()->GetPlayer(g_player1Id);
        if (!target.expired()) {
            /* The target must stay alive between expired() and lock(). */
            boost::shared_ptr<CharInfo> character = target.lock();

            Matrix34 matrix;
            matrix.SetIdentity();
            matrix.RotateY(m_rotation.y);
            matrix.RotateX(m_rotation.x);
            matrix.RotateZ(m_rotation.z);

            /* The first live target initializes the range. A const float loses the
             * guard byte. SLUS-21261 converts the integer 90000 to float at 0x3C6570. */
            static float s_lockonRangeSquared = 300 * 300;
            const Vector3 forward(matrix * Vector3(0.0f, 0.0f, 1.0f));
            Vector3 toTarget(character->m_position - m_position);
            const float distanceSquared = toTarget.LengthSquared();
            toTarget.Normalize();
            /* Both limits are strict. The cone has a half-angle of about 30 degrees. */
            if (distanceSquared < s_lockonRangeSquared && Dot(toTarget, forward) > 0.86603f) {
                boost::shared_ptr<Weapon::LockonTarget> lockonTarget =
                    boost::shared_ptr<Weapon::LockonTarget>(new Weapon::LockonTarget());
                if (lockonTarget) {
                    boost::shared_ptr<Player::PlayerBase> player =
                        boost::dynamic_pointer_cast<Player::PlayerBase>(character);
                    if (player && player->m_target) {
                        lockonTarget->SetTarget(player->m_target->GetTarget());
                        lockonTarget->CreateMark();
                    }
                }
                lockon->OnLockon();
                lockon->OnFire(lockonTarget, 1);
            } else {
                /* Outside the cone or range the weapon still fires without a target. */
                lockon->OnFire(boost::shared_ptr<Weapon::LockonTarget>(), 1);
            }
        }
    }
}

void EnemyWeapon::ShootLaser() {
    const u32 frame = g_gameState.clock.stageFrameCount;
    if (!CanShootOnFrame(frame)) {
        return;
    }
    m_lastShotAttemptFrame = frame;

    boost::shared_ptr<Weapon::WeaponLaserBase> laser =
        boost::dynamic_pointer_cast<Weapon::WeaponLaserBase>(m_weapon);
    if (laser) {
        laser->Shoot(Vector3(0.0f, 0.0f, 0.0f));
    }
}

bool EnemyWeapon::IsStick() const {
    if (m_weapon && m_weapon->GetType() == Weapon::Type::Stick) {
        return true;
    }
    return false;
}

bool EnemyWeapon::IsVacuum() const {
    if (m_weapon && m_weapon->GetType() == Weapon::Type::Vacuum) {
        return true;
    }
    return false;
}

void EnemyWeapon::StartStickAttack() {
    boost::shared_ptr<Weapon::WeaponStickBase> stick =
        boost::dynamic_pointer_cast<Weapon::WeaponStickBase>(m_weapon);
    if (stick) {
        stick->StartAttack();
    }
}

void EnemyWeapon::EndStickAttack() {
    boost::shared_ptr<Weapon::WeaponStickBase> stick =
        boost::dynamic_pointer_cast<Weapon::WeaponStickBase>(m_weapon);
    if (stick) {
        stick->EndAttack();
    }
}

bool EnemyWeapon::IsStickAttacking() const {
    boost::shared_ptr<Weapon::WeaponStickBase> stick =
        boost::dynamic_pointer_cast<Weapon::WeaponStickBase>(m_weapon);
    if (stick) {
        return stick->IsAttacking();
    }
    return false;
}

void EnemyWeapon::StartVacuum() {
    boost::shared_ptr<Weapon::WeaponVacuumBase> vacuum =
        boost::dynamic_pointer_cast<Weapon::WeaponVacuumBase>(m_weapon);
    if (vacuum) {
        vacuum->StartVacuum();
    }
}

void EnemyWeapon::StopVacuum() {
    boost::shared_ptr<Weapon::WeaponVacuumBase> vacuum =
        boost::dynamic_pointer_cast<Weapon::WeaponVacuumBase>(m_weapon);
    if (vacuum) {
        vacuum->StopVacuum();
    }
}

void EnemyWeapon::SetAlpha(float alpha) {
    m_materialParam.SetAlpha(alpha);
}

void EnemyWeapon::Drop(const Vector3 &velocity) {
    if (m_weapon) {
        SpawnScatteringWeapon(m_position, m_rotation, velocity, m_weapon->GetKind(), -1);
    }
}

void EnemyWeapon::Show() {
    if (m_weapon) {
        m_weapon->Show();
    }
}

void EnemyWeapon::Hide() {
    if (m_weapon) {
        m_weapon->Hide();
    }
}
