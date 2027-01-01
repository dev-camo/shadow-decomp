/* Player::Shadow::PlayerTarget (class name from RTTI). The file name is inferred from the class:
 * the North American Xbox release links most files of this folder in alphabetical order, and this
 * one (0xA35E0) stands between PlayerSoundBase.cpp and PlayerTargetBase.cpp there. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Player/PlayerTarget.h"

#include "Game/Math/AngleConversion.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/MinMax.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerWeaponBase.h"
#include "Game/Common/Target.h"
#include "Game/Common/TargetManageTask.h"
#include "Game/System/BitSet.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/System/RsFramework.h"
#include "Game/Math/Geometry.h"
#include <cmath>
#include "layout_check.h"

namespace Player {
namespace Shadow {

/* Pimpl implementation of PlayerTarget (0x64 bytes; class and member names inferred). */
class PlayerTarget::Impl {
  public:
    /* Bits of m_flags. */
    enum Flag { FLAG_HAS_WEAPON_TARGET = 0, FLAG_HAS_LOOK_AT_POSITION = 1 };

    Impl();
    ~Impl();

    void Init(PlayerTarget *parent, const boost::shared_ptr<PlayerBase> &owner);
    void Update();
    void SetLookAtPosition(const Vector3 &position, float duration);
    Vector3 GetLookAtPosition() const;
    Vector3 GetAimPosition() const;
    /* Turns localDir from the player's axes into the world's. Without the status bit AimWithBody
     * only the player's turn about the normal of the ground counts. */
    Vector3 ToWorldDir(const Vector3 &localDir);
    /* Turns the aim towards targetPos and returns the position at which it aims then. That is as
     * far away as targetPos. */
    Vector3 UpdateAimDirection(const Vector3 &targetPos);
    /* Finds the nearest target, the one to look at and the one for the weapon, and turns the
     * aim. */
    void SearchTargets();

    /* 0x00 */ BitSet32 m_flags; /* Flag */
    /* What SetLookAtPosition has set, and the seconds that are left for it. */
    /* 0x04 */ float m_overrideTimer;
    /* 0x08 */ Vector3 m_overridePosition;
    /* 0x14 */ Vector3 m_lookAtPosition;
    /* 0x20 */ Vector3 m_aimPosition;
    /* The direction of the aim in the player's own axes, and the angles of that direction. */
    /* 0x2C */ Vector3 m_localAimDir;
    /* 0x38 */ Angle3 m_aimRotation;
    /* 0x44 */ boost::weak_ptr<Target> m_weaponTarget;
    /* 0x4C */ boost::weak_ptr<Target> m_nearestTarget;
    /* 0x54 */ float m_weaponAimTimer; /* while it runs, the head looks where the weapon aims */
    /* 0x58 */ PlayerTarget *m_parent;
    /* 0x5C */ boost::shared_ptr<PlayerBase> m_owner;
};
CHECK_SIZEOF_GC(PlayerTarget::Impl, 0x64);
CHECK_SIZEOF_PS2(PlayerTarget::Impl, 0x80);

PlayerTarget::Impl::Impl() {
    m_flags.Clear();
    m_overrideTimer = 0.0f;
    m_weaponAimTimer = 0.0f;
    m_localAimDir = Vector3(0.0f, 0.0f, -1.0f);
    m_aimRotation = g_zeroRotation;
}

PlayerTarget::Impl::~Impl() {}

/* Gives the player's own Target its side and the flag by which a vacuum weapon finds it. In the
 * stages of the bosses and in those for two players it is also a target of the homing attack and of
 * weapons. The North American Xbox release prints "PlayerTarget : Boss Stage Setting" (0x44B908) in
 * the first case and "PlayerTarget : 2P Stage Setting" (0x44B8E8) in the second. */
void PlayerTarget::Impl::Init(PlayerTarget *parent, const boost::shared_ptr<PlayerBase> &owner) {
    m_parent = parent;
    m_owner = owner;

    boost::shared_ptr<Target> target = m_parent->GetTarget().lock();
    if (target) {
        u32 flags = target->m_flags;
        flags |= Target::Status::Vacuum | Target::Status::GroupGun | Target::Status::GroupPlayer;
        const StageInfo *record =
            StageInfoTable::Instance()->FindRecord(g_gameState.currentStage.stageNumber);
        if ((record->flags & StageInfo::FLAG_BOSS) != 0) {
            flags |= Target::Status::Homing | Target::Status::Weapon | Target::Status::LookAt;
        }
        if ((record->flags & StageInfo::FLAG_TWO_PLAYER) != 0) {
            flags |= Target::Status::Homing | Target::Status::Weapon | Target::Status::LookAt;
        }
        target->SetFlagWord(flags);
    }
}

void PlayerTarget::Impl::Update() {
    float dt = m_owner->GetFrameTime()->time;
    if (m_overrideTimer > 0.0f) {
        m_overrideTimer = Max(m_overrideTimer - dt, 0.0f);
    }
    if (m_weaponAimTimer > 0.0f) {
        m_weaponAimTimer = Max(m_weaponAimTimer - dt, 0.0f);
    }

    /* The original reads the timer before and after the search and does not use the times. */
    RsMicroTimer();
    SearchTargets();
    RsMicroTimer();

    if (m_owner->m_motion->IsAimed()) {
        m_weaponAimTimer = 1.0f;
    }

    if (m_weaponAimTimer > 0.0f) {
        m_lookAtPosition = m_aimPosition;
        m_flags.Set(FLAG_HAS_LOOK_AT_POSITION);
    } else if (m_overrideTimer > 0.0f) {
        m_lookAtPosition = m_overridePosition;
        m_flags.Set(FLAG_HAS_LOOK_AT_POSITION);
    }
}

void PlayerTarget::Impl::SetLookAtPosition(const Vector3 &position, float duration) {
    m_overridePosition = position;
    m_overrideTimer = duration;
}

Vector3 PlayerTarget::Impl::GetLookAtPosition() const {
    return m_lookAtPosition;
}

Vector3 PlayerTarget::Impl::GetAimPosition() const {
    return m_aimPosition;
}

Vector3 PlayerTarget::Impl::ToWorldDir(const Vector3 &localDir) {
    if (m_owner->m_status.Test(PlayerStatus::AimWithBody)) {
        return m_owner->TransformDirection(localDir);
    }
    return m_owner->m_smoothNormalMatrix * RotateY(localDir, m_owner->m_rotation.y);
}

Vector3 PlayerTarget::Impl::UpdateAimDirection(const Vector3 &targetPos) {
    Vector3 curDir = m_owner->TransformDirection(m_localAimDir);
    Vector3 desiredDir = targetPos - m_owner->m_position;
    float dist = desiredDir.Length();
    desiredDir.Normalize();

    float maxAngle = DegreesToRadians(360.0f * m_owner->GetFrameTime()->time);
    float cosLimit = std::cos(maxAngle);
    if (Dot(curDir, desiredDir) < cosLimit) {
        Vector3 axis = Cross(curDir, desiredDir).Normalized();
        Matrix34 rot;
        rot = AxisAngleToMatrix(axis, maxAngle);
        desiredDir = rot * curDir;
    }

    m_localAimDir = m_owner->GetLocalDirection(desiredDir + m_owner->m_position);
    m_aimRotation = AnglesToRotation(ForwardToAngles(m_localAimDir));

    return m_owner->m_position + desiredDir * dist;
}

void PlayerTarget::Impl::SearchTargets() {
    Vector3 forward = Vector3(0.0f, 0.0f, -1.0f);
    forward = RotateY(forward, m_parent->GetSideAngle());
    forward = ToWorldDir(forward);

    m_weaponTarget.reset();

    boost::shared_ptr<TargetSearchList> searchList;
    searchList.reset(TargetManager::Instance()->CreateSearchList());
    searchList->KeepInCone(m_owner->m_position, forward, 0.0f);
    searchList->ExcludeTarget(m_parent->GetTarget());
    searchList->KeepFacing(m_owner->m_position);
    m_nearestTarget = searchList->FindNearest(m_owner->m_position);

    m_flags.Reset(FLAG_HAS_LOOK_AT_POSITION);
    m_flags.Reset(FLAG_HAS_WEAPON_TARGET);

    m_lookAtPosition = m_owner->m_position + forward * MetersToUnits(100.0f);
    Vector3 targetPos;
    targetPos = m_lookAtPosition;

    /* The target to look at. */
    {
        TargetSearchList lookList(*searchList);
        lookList.KeepFlags(Target::Status::LookAt);
        boost::weak_ptr<Target> weakLook = lookList.FindNearest(m_owner->m_position);
        boost::shared_ptr<Target> lookTarget = weakLook.lock();
        if (lookTarget) {
            m_lookAtPosition = lookTarget->GetClosestPoint(&m_owner->m_position);
            m_flags.Set(FLAG_HAS_LOOK_AT_POSITION);
        }
    }

    if (m_owner->m_weapon) {
        /* The original asks for the type of the weapon and does not use it. */
        m_owner->m_weapon->GetType();
        if (m_owner->m_status.Test(PlayerStatus::SearchWeaponTarget)) {
            /* The target for the weapon: within 45 degrees of the direction ahead, which the stick
             * can turn to the side, and at most 20 degrees to the left or right of where the player
             * faces. */
            searchList->KeepFlags(Target::Status::Weapon);
            searchList->KeepInCone(m_owner->m_position, forward, 0.7071f);

            Vector3 leftPlane = m_owner->TransformDirection(Vector3(0.9397f, 0.0f, -0.34202f));
            searchList->KeepInCone(m_owner->m_position, leftPlane, 0.0f);

            Vector3 rightPlane = m_owner->TransformDirection(Vector3(-0.9397f, 0.0f, -0.34202f));
            searchList->KeepInCone(m_owner->m_position, rightPlane, 0.0f);

            searchList->KeepInRange(m_owner->m_position, m_owner->m_weapon->GetRange());

            boost::weak_ptr<Target> weakWeapon = searchList->FindNearest(m_owner->m_position);
            boost::shared_ptr<Target> weaponTarget = weakWeapon.lock();
            if (weaponTarget) {
                m_weaponTarget = weaponTarget;
                targetPos = weaponTarget->GetClosestPoint(&m_owner->m_position);
                m_flags.Set(FLAG_HAS_WEAPON_TARGET);
            }
        }
    }

    m_aimPosition = UpdateAimDirection(targetPos);
}

PlayerTarget::PlayerTarget(const boost::shared_ptr<PlayerBase> &owner)
    : PlayerTargetBase(owner), m_impl(new Impl()) {
    m_impl->Init(this, owner);
}

PlayerTarget::~PlayerTarget() {}

void PlayerTarget::Update() {
    PlayerTargetBase::Update();
    m_impl->Update();
}

bool PlayerTarget::HasLookAtPosition() {
    return m_impl->m_flags.Test(Impl::FLAG_HAS_LOOK_AT_POSITION);
}

bool PlayerTarget::HasWeaponTarget() {
    return m_impl->m_flags.Test(Impl::FLAG_HAS_WEAPON_TARGET);
}

void PlayerTarget::SetLookAtPosition(const Vector3 &position, float duration) {
    m_impl->SetLookAtPosition(position, duration);
}

Vector3 PlayerTarget::GetLookAtPosition() {
    return m_impl->GetLookAtPosition();
}

Vector3 PlayerTarget::GetAimPosition() {
    return m_impl->GetAimPosition();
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

PlayerTargetBase *CreateTarget(const boost::shared_ptr<PlayerBase> &owner) {
    return new PlayerTarget(owner);
}

} // namespace Shadow
} // namespace Player
