#include "Game/PlayerShadowTarget.h"

#include "Game/AngleConversion.h"
#include "Game/MetersToUnits.h"
#include "Game/MinMax.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/Target.h"
#include "Game/TargetManageTask.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/GameState.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/RsFramework.h"
#include "Game/fn_8040_vector_types.h"
#include <cmath>
#include "layout_check.h"

namespace Player {
namespace Shadow {

/* Pimpl implementation of Player::Shadow::PlayerTarget (0x64 bytes; placeholder name). */
class UnkPlayerShadowTargetImpl_800B7538 {
  public:
    UnkPlayerShadowTargetImpl_800B7538();
    ~UnkPlayerShadowTargetImpl_800B7538();

    void Init(PlayerTarget *parent, const boost::shared_ptr<PlayerBase> &owner);
    void Update();
    void SetOverride(const Vector3 &position, float duration);
    Vector3 GetAimPos() const;
    Vector3 GetSmoothedAimPos() const;
    Vector3 ToWorldDir(const Vector3 &localDir);
    Vector3 UpdateAimDirection(const Vector3 &targetPos);
    void SearchTargets();

    /* 0x00 */ UnkBitFlags_80014E04 m_flags;
    /* 0x04 */ float m_overrideTimer;
    /* 0x08 */ Vector3 m_overridePos;
    /* 0x14 */ Vector3 m_aimPos;
    /* 0x20 */ Vector3 m_smoothedAimPos;
    /* 0x2C */ Vector3 m_localAimDir;
    /* 0x38 */ UnkRotation3 m_aimRotation;
    /* 0x44 */ boost::weak_ptr<Target> m_weaponTarget;
    /* 0x4C */ boost::weak_ptr<Target> m_nearestTarget;
    /* 0x54 */ float m_weaponAimTimer;
    /* 0x58 */ PlayerTarget *m_parent;
    /* 0x5C */ boost::shared_ptr<PlayerBase> m_owner;
};
CHECK_SIZEOF(UnkPlayerShadowTargetImpl_800B7538, 0x64);

UnkPlayerShadowTargetImpl_800B7538::UnkPlayerShadowTargetImpl_800B7538() {
    m_flags.Clear();
    m_overrideTimer = 0.0f;
    m_weaponAimTimer = 0.0f;
    m_localAimDir = Vector3(0.0f, 0.0f, -1.0f);
    m_aimRotation = lbl_805E07B8;
}

UnkPlayerShadowTargetImpl_800B7538::~UnkPlayerShadowTargetImpl_800B7538() {}

void UnkPlayerShadowTargetImpl_800B7538::Init(PlayerTarget *parent,
                                              const boost::shared_ptr<PlayerBase> &owner) {
    m_parent = parent;
    m_owner = owner;

    boost::shared_ptr<Target> target = m_parent->GetTarget().lock();
    if (target.get() != 0) {
        u32 flags = target.get()->m_flags;
        flags |= 0x90080;
        const UnkRecord_80176C3C *record =
            UnkObject_800B74B4::Instance()->FindRecord(g_gameState.currentStage.stageId);
        if ((record->field_0x8 & 1) != 0) {
            flags |= 0x2C00;
        }
        if ((record->field_0x8 & 4) != 0) {
            flags |= 0x2C00;
        }
        target->SetFlagWord(flags);
    }
}

void UnkPlayerShadowTargetImpl_800B7538::Update() {
    float dt = *m_owner->field_0x60;
    if (m_overrideTimer > 0.0f) {
        m_overrideTimer = Max(m_overrideTimer - dt, 0.0f);
    }
    if (m_weaponAimTimer > 0.0f) {
        m_weaponAimTimer = Max(m_weaponAimTimer - dt, 0.0f);
    }

    RsMicroTimer();
    SearchTargets();
    RsMicroTimer();

    if (m_owner->m_motion->fn_800AA640()) {
        m_weaponAimTimer = 1.0f;
    }

    if (m_weaponAimTimer > 0.0f) {
        m_aimPos = m_smoothedAimPos;
        m_flags.Set(1);
    } else if (m_overrideTimer > 0.0f) {
        m_aimPos = m_overridePos;
        m_flags.Set(1);
    }
}

void UnkPlayerShadowTargetImpl_800B7538::SetOverride(const Vector3 &position, float duration) {
    m_overridePos = position;
    m_overrideTimer = duration;
}

Vector3 UnkPlayerShadowTargetImpl_800B7538::GetAimPos() const {
    return m_aimPos;
}

Vector3 UnkPlayerShadowTargetImpl_800B7538::GetSmoothedAimPos() const {
    return m_smoothedAimPos;
}

Vector3 UnkPlayerShadowTargetImpl_800B7538::ToWorldDir(const Vector3 &localDir) {
    if (m_owner.get()->m_status.Test(PlayerStatus::AimWithBody)) {
        return m_owner->TransformDirection(localDir);
    }
    return m_owner->m_smoothNormalMatrix * RotateY(localDir, m_owner->m_rotation.y);
}

Vector3 UnkPlayerShadowTargetImpl_800B7538::UpdateAimDirection(const Vector3 &targetPos) {
    Vector3 curDir = m_owner->TransformDirection(m_localAimDir);
    Vector3 desiredDir = targetPos - m_owner->m_position;
    float dist = desiredDir.Length();
    desiredDir.Normalize();

    float maxAngle = DegreesToRadians(360.0f * (*m_owner->field_0x60));
    float cosLimit = std::cos(maxAngle);
    if (Dot(curDir, desiredDir) < cosLimit) {
        Vector3 axis = Cross(curDir, desiredDir).Normalized();
        Matrix34 rot;
        rot = fn_8040FD8C(axis, maxAngle);
        desiredDir = rot * curDir;
    }

    m_localAimDir = m_owner->GetLocalDirection(desiredDir + m_owner->m_position);
    m_aimRotation = fn_800576CC(fn_8040F760(m_localAimDir));

    return m_owner->m_position + desiredDir * dist;
}

void UnkPlayerShadowTargetImpl_800B7538::SearchTargets() {
    Vector3 forward = Vector3(0.0f, 0.0f, -1.0f);
    forward = RotateY(forward, m_parent->GetLeanAngle());
    forward = ToWorldDir(forward);

    m_weaponTarget.reset();

    boost::shared_ptr<TargetSearchList> searchList;
    searchList.reset(UnkTargetManager_80060058::Instance()->CreateSearchList());
    searchList->KeepInCone(m_owner->m_position, forward, 0.0f);
    searchList->ExcludeTarget(m_parent->GetTarget());
    searchList->KeepFacing(m_owner->m_position);
    m_nearestTarget = searchList->FindNearest(m_owner->m_position);

    m_flags.Reset(1);
    m_flags.Reset(0);

    m_aimPos = m_owner.get()->m_position + forward * MetersToUnits(100.0f);
    Vector3 targetPos;
    targetPos = m_aimPos;

    {
        TargetSearchList lookList(*searchList);
        lookList.KeepFlags(0x2000);
        boost::weak_ptr<Target> weakLook = lookList.FindNearest(m_owner->m_position);
        boost::shared_ptr<Target> lookTarget = weakLook.lock();
        if (lookTarget.get() != 0) {
            m_aimPos = lookTarget->fn_801E73EC(&m_owner->m_position);
            m_flags.Set(1);
        }
    }

    if (m_owner->m_weapon != 0) {
        m_owner->m_weapon->UnkSlot6();
        if (m_owner->m_status.Test(PlayerStatus::SearchWeaponTarget)) {
            searchList->KeepFlags(0x800);
            searchList->KeepInCone(m_owner->m_position, forward, 0.7071f);

            Vector3 leftPlane = m_owner->TransformDirection(Vector3(0.9397f, 0.0f, -0.34202f));
            searchList->KeepInCone(m_owner->m_position, leftPlane, 0.0f);

            Vector3 rightPlane = m_owner->TransformDirection(Vector3(-0.9397f, 0.0f, -0.34202f));
            searchList->KeepInCone(m_owner->m_position, rightPlane, 0.0f);

            searchList->KeepInRange(m_owner->m_position, m_owner->m_weapon->UnkSlot7());

            boost::weak_ptr<Target> weakWeapon = searchList->FindNearest(m_owner->m_position);
            boost::shared_ptr<Target> weaponTarget = weakWeapon.lock();
            if (weaponTarget.get() != 0) {
                m_weaponTarget = weaponTarget;
                targetPos = weaponTarget->fn_801E73EC(&m_owner->m_position);
                m_flags.Set(0);
            }
        }
    }

    m_smoothedAimPos = UpdateAimDirection(targetPos);
}

PlayerTarget::PlayerTarget(const boost::shared_ptr<PlayerBase> &owner)
    : PlayerTargetBase(owner), m_impl(new UnkPlayerShadowTargetImpl_800B7538()) {
    m_impl->Init(this, owner);
}

PlayerTarget::~PlayerTarget() {}

void PlayerTarget::Update() {
    PlayerTargetBase::Update();
    m_impl->Update();
}

bool PlayerTarget::HasAimPos() {
    return m_impl->m_flags.Test(1);
}

bool PlayerTarget::HasWeaponTarget() {
    return m_impl->m_flags.Test(0);
}

void PlayerTarget::SetAimOverride(const Vector3 &position, float duration) {
    m_impl->SetOverride(position, duration);
}

Vector3 PlayerTarget::GetAimPos() {
    return m_impl->GetAimPos();
}

Vector3 PlayerTarget::GetSmoothedAimPos() {
    return m_impl->GetSmoothedAimPos();
}

boost::weak_ptr<Target> PlayerTarget::GetWeaponTarget() {
    return m_impl->m_weaponTarget;
}

boost::weak_ptr<Target> PlayerTarget::GetNearestTarget() {
    return m_impl->m_nearestTarget;
}

Vector3 PlayerTarget::TransformToWorld(const Vector3 &vector) {
    Vector3 rotated;
    rotated = RotateX(vector, m_impl->m_aimRotation.x);
    rotated = RotateY(rotated, m_impl->m_aimRotation.y);
    if (m_owner->m_status.Test(PlayerStatus::AimWithBody)) {
        return m_owner->TransformDirection(rotated);
    }
    return m_owner->m_smoothNormalMatrix * RotateY(rotated, m_owner->m_rotation.y);
}

} // namespace Shadow
} // namespace Player

extern "C" Player::PlayerTargetBase *
fn_800B66A0(const boost::shared_ptr<Player::PlayerBase> &owner) {
    return new Player::Shadow::PlayerTarget(owner);
}
