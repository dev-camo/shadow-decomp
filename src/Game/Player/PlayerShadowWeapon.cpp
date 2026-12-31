/* Player::Shadow::ShadowWeapon (file name inferred from the RTTI strings of its neighbours,
 * @unnamed@PlayerShadowWeaponGun_cpp@ and the like).
 *
 * The held weapon's kind and type are read through the accessors GetKind and GetType where the
 * original calls operator-> or GetKind's copy out of line, and in the AddWeapon that takes a
 * weapon, whose registers need the enum that GetKind returns. Elsewhere the original reads them
 * without a call; there this file uses GetKind or the plain member. */
#include "Game/Player/PlayerShadowWeapon.h"
#include "Game/Player/PlayerShadow.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerMotionEventArgs.h"
#include "Game/Player/PlayerTargetBase.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Motion/MotionUtility.h"
#include "boost/bind.hpp"
#include "Game/Player/PlayerOption.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Math/Random.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Weapon/WeaponBase.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Weapon/ScatteringWeapon.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Sound/SoundId.h"

/* The largest recoil offset of the held weapon, along the player's facing direction (name
 * inferred). */
static Vector3 s_maxRecoil(0.0f, 0.0f, 3.0f);

namespace Player {
namespace Shadow {

ShadowWeapon::ShadowWeapon(Task *parent, const boost::shared_ptr<PlayerBase> &owner)
    : WeaponBase(parent, owner) {
    m_name = "ShadowWeapon";
    m_control = 0;
    m_flags.Clear();
    m_recoil.Clear();
    m_gripAngle = 0.0f;
}

ShadowWeapon::~ShadowWeapon() {
    ReleaseWeapon();
}

void ShadowWeapon::Update(float) {
    float dt = m_owner->GetFrameTime()->time;

    m_flags.Reset(FLAG_FIRED);
    m_flags.Reset(FLAG_MELEE_HIT);
    if (m_weapon) {
        UpdateWeaponTransform();
        m_weapon->Update(dt);
        if (m_control) {
            m_control->Update(dt);
        }
    }

    if (m_weapon && HasFired()) {
        Vector3 kick(RotateY(s_maxRecoil, m_owner->m_target->GetSideAngle()));
        m_recoil += kick * m_weapon->GetShootReaction();
        m_recoil += kick * Weapon::GetShootReaction(m_weapon->GetKind());

        int vibration = Weapon::GetVibrationKind(GetKind());
        if (vibration != -1 && m_owner->GetUserID() != -1) {
            Vibration::Start(vibration, m_owner->GetUserID());
        }

        float maxLength = s_maxRecoil.LengthSquared();
        if (m_recoil.LengthSquared() > maxLength) {
            float length = s_maxRecoil.Length();
            m_recoil = m_recoil.Normalized() * length;
        }
    }
    m_recoil *= 0.859375f;
}

void ShadowWeapon::AddWeapon(Weapon::Kind::Id kind, int ammo) {
    const unsigned short sound = Weapon::GetPickupSound(kind);
    if (sound != 0xFFFF) {
        AudioManager::Instance()->Play(sound, 0, 0);
    }

    if (m_weapon) {
        if (kind == m_weapon->GetKind()) {
            if (ammo < 0) {
                ammo = Weapon::GetDefaultAmmo(kind);
            }
            AddAmmo(ammo);
            return;
        }
        ReleaseWeapon();
    }
    CreateWeapon(kind, ammo);
}

void ShadowWeapon::AddWeapon(const boost::shared_ptr<Weapon::WeaponBase> &weapon, int ammo) {
    Weapon::Kind::Id kind = weapon->GetKind();
    if (m_weapon) {
        if (kind == m_weapon->GetKind()) {
            if (ammo < 0) {
                ammo = Weapon::GetDefaultAmmo(kind);
            }
            AddAmmo(ammo);
            return;
        }
        ReleaseWeapon();
    }
    SetWeapon(weapon, ammo);
}

boost::shared_ptr<Weapon::WeaponBase> ShadowWeapon::GetWeapon() {
    return m_weapon;
}

Weapon::Kind::Id ShadowWeapon::GetKind() {
    if (m_weapon) {
        return m_weapon->GetKind();
    }
    return Weapon::Kind::None;
}

int ShadowWeapon::GetType() {
    if (m_weapon) {
        return m_weapon->GetType();
    }
    return 0;
}

float ShadowWeapon::GetRange() {
    if (m_weapon) {
        return m_weapon->GetRange();
    }
    return 0.0f;
}

void ShadowWeapon::StartUse() {
    m_flags.Set(FLAG_TRIGGER);
    m_flags.Reset(FLAG_CANCEL);
    m_owner->m_status.Set(PlayerStatus::UseWeapon);
}

void ShadowWeapon::CancelUse() {
    m_flags.Set(FLAG_CANCEL);
    m_flags.Reset(FLAG_TRIGGER);
    m_owner->m_status.Reset(PlayerStatus::UseWeapon);
}

void ShadowWeapon::EndUse() {
    m_flags.Reset(FLAG_TRIGGER);
    m_owner->m_status.Reset(PlayerStatus::UseWeapon);
}

void ShadowWeapon::CastWeapon() {
    if (!m_owner->m_status.Test(PlayerStatus::WeaponLocked)) {
        m_flags.Reset(FLAG_TRIGGER);
        m_owner->m_status.Reset(PlayerStatus::UseWeapon);
        DropWeapon();
    }
}

void ShadowWeapon::RemoveWeapon() {
    m_flags.Reset(FLAG_TRIGGER);
    m_owner->m_status.Reset(PlayerStatus::UseWeapon);
    ReleaseWeapon();
}

void ShadowWeapon::Hide() {
    if (m_weapon) {
        m_weapon->Hide();
    }
}

void ShadowWeapon::Show() {
    if (m_weapon) {
        m_weapon->Show();
    }
}

bool ShadowWeapon::CanAddAmmo() {
    return true;
}

bool ShadowWeapon::IsAttacking() {
    return m_flags.Test(FLAG_ATTACKING);
}

bool ShadowWeapon::HasFired() {
    return m_flags.Test(FLAG_FIRED);
}

bool ShadowWeapon::HasMeleeHit() {
    return m_flags.Test(FLAG_MELEE_HIT);
}

void ShadowWeapon::DropWeapon() {
    if (m_weapon) {
        Vector3 position;
        Vector3 velocity;
        Angle3 rotation;
        m_weapon->GetTransform(&position, &rotation);

        if (m_owner->m_status.Test(PlayerStatus::Drive)) {
            velocity = Vector3(-8.0f, 20.0f, 15.0f);
        } else {
            velocity = Vector3(0.0f, 20.0f, 10.0f);
        }
        velocity = m_owner->TransformDirection(velocity);

        Vector3 forward(m_owner->GetUp());
        Vector3 origin(m_owner->m_position);
        Vector3 toWeapon(position - origin);
        origin += Dot(toWeapon, forward) * forward;
        SpawnScatteringWeaponClipped(origin, position, rotation, velocity, m_weapon->GetKind(),
                                     GetAmmo());

        if (GetAmmo() == 0 && RandomFloat() <= 0.2f) {
            AudioManager::Instance()->Play(SE_SD37_VOICE8, 0, 0);
        }
        m_owner->m_pickupWaitTime = 0.5f;
        ReleaseWeapon();
    }
}

void ShadowWeapon::EnableWeaponIK() {
    if (!m_weapon || !m_weapon->IsAlwaysAimed()) {
        if (m_owner->m_motion) {
            m_owner->m_motion->SetAiming(true);
        }
    }
}

void ShadowWeapon::DisableWeaponIK() {
    if (!m_weapon || !m_weapon->IsAlwaysAimed()) {
        if (m_owner->m_motion) {
            m_owner->m_motion->SetAiming(false);
        }
    }
}

int ShadowWeapon::GetAmmo() {
    PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(m_owner->GetUserID());
    if (playerStatus) {
        return playerStatus->m_bullets.Get();
    }
    return 0;
}

void ShadowWeapon::SetAmmo(int ammo) {
    PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(m_owner->GetUserID());
    if (playerStatus) {
        playerStatus->m_bullets.Set(ammo);
    }
}

void ShadowWeapon::AddAmmo(int amount) {
    PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(m_owner->GetUserID());
    if (playerStatus && (amount > 0 || !m_owner->m_status.Test(PlayerStatus::UnlimitedBullet))) {
        playerStatus->m_bullets.Add(amount);
    }
}

bool ShadowWeapon::HasAmmo() {
    if (m_owner->m_status.Test(PlayerStatus::UnlimitedBullet)) {
        return true;
    }
    PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(m_owner->GetUserID());
    if (playerStatus) {
        return playerStatus->m_bullets.Get() > 0;
    }
    return false;
}

void ShadowWeapon::UpdateWeaponTransform() {
    PlayerMotionNode *node = m_owner->m_motion->GetNode(PlayerMotion::NODE_LEFT_HAND);
    Vector3 position(node->position);
    Angle3 rotation = ForwardUpToRotationZXY(node->forward, node->up);
    m_weapon->SetTransform(&position, &rotation);
}

void ShadowWeapon::SetWeapon(const boost::shared_ptr<Weapon::WeaponBase> &weapon, int ammo) {
    m_weapon = weapon;
    if (m_weapon) {
        if (ammo < 0) {
            ammo = Weapon::GetDefaultAmmo(m_weapon->m_kind);
        }
        SetAmmo(ammo);
    } else {
        SetAmmo(0);
    }
    m_flags.Reset(FLAG_TRIGGER);
    m_flags.Reset(FLAG_ATTACKING);

    if (m_weapon) {
        switch (m_weapon->GetType()) {
        case Weapon::Type::Gun:
        case Weapon::Type::Laser:
            m_control = CreateControlGun(this, m_weapon);
            break;
        case Weapon::Type::Cannon:
            m_control = CreateControlCannon(this, m_weapon);
            break;
        case Weapon::Type::Lockon:
            m_control = CreateControlLockon(this, m_weapon);
            break;
        case Weapon::Type::Stick:
            m_control = CreateControlStick(this, m_weapon);
            break;
        case Weapon::Type::Vacuum:
            m_control = CreateControlVacuum(this, m_weapon);
            break;
        }

        if (m_weapon->IsAlwaysAimed()) {
            m_owner->m_motion->SetAiming(true);
        }
        WeaponModel *model = m_weapon->m_model;
        if (model && m_owner->m_motion) {
            model->SetMaterialParam(m_owner->m_motion->GetMaterialParam());
        }
        m_owner->m_motion->SelectHandPair(Weapon::GetHandPair(m_weapon->m_kind));
        m_owner->m_motion->SetIKTarget(PlayerMotion::LIMB_LEFT_ARM,
                                       boost::bind(&ShadowWeapon::OnIKEvent, this, _1));
        m_gripOffset = m_weapon->GetGripOffset();
        m_gripAngle = 90.0f * Weapon::GetGripAngleRatio(m_weapon->m_kind);

        m_owner->m_status.Set(PlayerStatus::HasWeapon);
        if (!m_owner->m_status.Test(PlayerStatus::Super)) {
            PlayerStageStatus *playerStatus =
                StageStatus::Instance()->GetPlayer(m_owner->GetUserID());
            if (playerStatus) {
                playerStatus->m_buttons.SetWeaponType(m_weapon->m_type);
                playerStatus->m_buttons.SetWeaponKind(m_weapon->m_kind);
            }
        }
        if (m_owner->IsHidden()) {
            Hide();
        }
    }
}

void ShadowWeapon::CreateWeapon(Weapon::Kind::Id kind, int ammo) {
    SetWeapon(
        Weapon::CreateWeapon(m_owner->m_options->GetOption(PlayerOptions::OPTION_EXTERNAL), kind),
        ammo);
}

void ShadowWeapon::ReleaseWeapon() {
    if (m_weapon) {
        m_weapon.reset();
    }
    if (m_control) {
        delete m_control;
    }
    m_control = 0;

    if (m_owner->m_motion) {
        m_owner->m_motion->SelectHandPair(0);
        m_owner->m_motion->ClearIKTarget(PlayerMotion::LIMB_LEFT_ARM);
        m_owner->m_motion->SetAiming(false);
    }
    m_owner->m_status.Reset(PlayerStatus::HasWeapon);

    PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(m_owner->GetUserID());
    if (playerStatus) {
        playerStatus->m_buttons.SetWeaponType(0);
        playerStatus->m_buttons.SetWeaponKind(Weapon::Kind::None);
    }
}

void ShadowWeapon::OnIKEvent(IKEventArgs &args) {
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, args.param->matrix);

    float angle = m_gripAngle * (g_pi / 180.0f);
    Vector3 position;
    position = RotateY(m_gripOffset, angle + m_owner->m_target->GetSideAngle());
    position = m_owner->m_target->TransformToWorld(position);
    position += m_owner->m_target->TransformToWorld(m_recoil);
    position += GetTranslation(&matrix);
    *args.targetPosition = position;
}

ShadowWeapon *ShadowWeapon::Create(Task *parent, const boost::shared_ptr<PlayerBase> &player) {
    return new ShadowWeapon(parent, player);
}

} // namespace Shadow
} // namespace Player
