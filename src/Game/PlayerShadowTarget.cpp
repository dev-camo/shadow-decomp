#include "Game/PlayerShadowTarget.h"

#include "Game/AngleConversion.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/Target.h"
#include "Game/TargetManageTask.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/fn_80051A94.h"
#include "Game/fn_8040_vector_types.h"
#include <cmath>
#include "layout_check.h"

extern "C" {
UnkTargetManager_80060058 *fn_80060058(void);
Fn8040Vector3 fn_80079508(Player::PlayerBase *player, const Fn8040Vector3 &worldPos);
UnkRotation3 fn_800576CC(const Fn8040Vector2 &angles);
}

extern UnkObject_800B74B4 *lbl_805EE01C;

/* Singleton accessor emitted here (USA 0x800B74B4). Uses the shared pointer lbl_805EE01C and a
 * TU-local 4-byte static storage object. */
class UnkObject_800B74B4 {
  public:
    u32 field_0x0;
};

static UnkObject_800B74B4 s_unkObject_805EE5F8;

namespace Player {
namespace Shadow {

/* Pimpl implementation of Player::Shadow::PlayerTarget (0x64 bytes; placeholder name). */
class UnkPlayerShadowTargetImpl_800B7538 {
  public:
    UnkPlayerShadowTargetImpl_800B7538();
    ~UnkPlayerShadowTargetImpl_800B7538();

    void Init(PlayerTarget *parent, const boost::shared_ptr<PlayerBase> &owner);
    void Update();
    void SetOverride(const Fn8040Vector3 &position, float duration);
    Fn8040Vector3 GetAimPos() const;
    Fn8040Vector3 GetSmoothedAimPos() const;
    Fn8040Vector3 ToWorldDir(const Fn8040Vector3 &localDir);
    Fn8040Vector3 UpdateAimDirection(const Fn8040Vector3 &targetPos);
    void SearchTargets();

    /* 0x00 */ UnkBitFlags_80014E04 m_flags;
    /* 0x04 */ float m_overrideTimer;
    /* 0x08 */ Fn8040Vector3 m_overridePos;
    /* 0x14 */ Fn8040Vector3 m_aimPos;
    /* 0x20 */ Fn8040Vector3 m_smoothedAimPos;
    /* 0x2C */ Fn8040Vector3 m_localAimDir;
    /* 0x38 */ UnkRotation3 m_aimRotation;
    /* 0x44 */ boost::weak_ptr<Target> m_weaponTarget;
    /* 0x4C */ boost::weak_ptr<Target> m_nearestTarget;
    /* 0x54 */ float m_weaponAimTimer;
    /* 0x58 */ PlayerTarget *m_parent;
    /* 0x5C */ boost::shared_ptr<PlayerBase> m_owner;
};
CHECK_SIZEOF(UnkPlayerShadowTargetImpl_800B7538, 0x64);

UnkPlayerShadowTargetImpl_800B7538::UnkPlayerShadowTargetImpl_800B7538()
    : m_aimRotation(0.0f, 0.0f, 0.0f) {
    m_flags.Clear();
    m_overrideTimer = 0.0f;
    m_weaponAimTimer = 0.0f;
    m_localAimDir = Fn8040Vector3(0.0f, 0.0f, -1.0f);
    m_aimRotation = lbl_805E07B8;
}

/* Matching workaround: #pragma auto_inline on keeps boost::checked_delete<UnkPlayerShadowTargetImpl_800B7538>
 * out of line in scoped_ptr::~scoped_ptr under -inline noauto (same pattern as
 * PlayerShadowMotionHand.cpp and PlayerShadowMotionEye.cpp). Revisit if a cleaner inline trigger
 * is found. */
#pragma auto_inline on
UnkPlayerShadowTargetImpl_800B7538::~UnkPlayerShadowTargetImpl_800B7538() {}
#pragma auto_inline reset

} // namespace Shadow
} // namespace Player

extern "C" UnkObject_800B74B4 *fn_800B74B4(void) {
    if (lbl_805EE01C == 0) {
        lbl_805EE01C = &s_unkObject_805EE5F8;
    }
    return lbl_805EE01C;
}

namespace Player {
namespace Shadow {

void UnkPlayerShadowTargetImpl_800B7538::Init(PlayerTarget *parent,
                                              const boost::shared_ptr<PlayerBase> &owner) {
    m_parent = parent;
    m_owner = owner;

    boost::shared_ptr<Target> target = m_parent->fn_80206574().lock();
    if (target.get() != 0) {
        u32 flags = target.get()->m_flags;
        flags |= 0x90080;
        const UnkRecord_80176C3C *record =
            fn_80176C3C(fn_800B74B4(), lbl_8057D6A0.field_0xA8.field_0x0);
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
        m_overrideTimer = fn_80070494(m_overrideTimer - dt, 0.0f);
    }
    if (m_weaponAimTimer > 0.0f) {
        m_weaponAimTimer = fn_80070494(m_weaponAimTimer - dt, 0.0f);
    }

    fn_80051A94();
    SearchTargets();
    fn_80051A94();

    if (m_owner->field_0x230->fn_800AA640()) {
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

void UnkPlayerShadowTargetImpl_800B7538::SetOverride(const Fn8040Vector3 &position,
                                                     float duration) {
    m_overridePos = position;
    m_overrideTimer = duration;
}

Fn8040Vector3 UnkPlayerShadowTargetImpl_800B7538::GetAimPos() const {
    return m_aimPos;
}

Fn8040Vector3 UnkPlayerShadowTargetImpl_800B7538::GetSmoothedAimPos() const {
    return m_smoothedAimPos;
}

Fn8040Vector3 UnkPlayerShadowTargetImpl_800B7538::ToWorldDir(const Fn8040Vector3 &localDir) {
    if (fn_8006CD78(m_owner.get()->field_0xA8.field_0x0, 0x40)) {
        return fn_80079628(m_owner.get(), &localDir);
    }
    return m_owner->field_0x198 * fn_8040D0AC(localDir, m_owner->m_rotation.y);
}

Fn8040Vector3
UnkPlayerShadowTargetImpl_800B7538::UpdateAimDirection(const Fn8040Vector3 &targetPos) {
    Fn8040Vector3 curDir = fn_80079628(m_owner.get(), &m_localAimDir);
    Fn8040Vector3 desiredDir = fn_8040CD74(&targetPos, &m_owner->m_position);
    float dist = fn_8040CF50(desiredDir);
    fn_8040CE74(&desiredDir);

    float maxAngle = DegreesToRadians(360.0f * (*m_owner->field_0x60));
    float cosLimit = std::cos(maxAngle);
    if (fn_8040CF90(curDir, desiredDir) < cosLimit) {
        Fn8040Vector3 axis = fn_8040CEE8(fn_8040CFB8(curDir, desiredDir));
        Fn8040Matrix34 rot;
        rot = fn_8040FD8C(&axis, maxAngle);
        desiredDir = fn_8040B67C(rot, curDir);
    }

    m_localAimDir = fn_80079508(m_owner.get(), desiredDir + m_owner->m_position);
    m_aimRotation = fn_800576CC(fn_8040F760(&m_localAimDir));

    return m_owner->m_position + desiredDir * dist;
}

void UnkPlayerShadowTargetImpl_800B7538::SearchTargets() {
    Fn8040Vector3 forward = Fn8040Vector3(0.0f, 0.0f, -1.0f);
    forward = fn_8040D0AC(forward, m_parent->fn_80206AD4());
    forward = ToWorldDir(forward);

    m_weaponTarget.reset();

    boost::shared_ptr<TargetSearchList> searchList;
    searchList.reset(fn_80060058()->CreateSearchList());
    searchList->KeepInCone(m_owner->m_position, forward, 0.0f);
    searchList->ExcludeTarget(m_parent->fn_80206574());
    searchList->KeepFacing(m_owner->m_position);
    m_nearestTarget = searchList->FindNearest(m_owner->m_position);

    m_flags.Reset(1);
    m_flags.Reset(0);

    m_aimPos = m_owner.get()->m_position + forward * 1000.0f;
    Fn8040Vector3 targetPos;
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

    if (m_owner->field_0x238 != 0) {
        m_owner->field_0x238->UnkSlot6();
        if (fn_8006CD78(m_owner->field_0xA8.field_0x0, 0x41)) {
            searchList->KeepFlags(0x800);
            searchList->KeepInCone(m_owner->m_position, forward, 0.7071f);

            /* Matching workaround: taking the address of each Fn8040Vector3 temporary directly
             * (MWCC extension) places the argument temporary below fn_80079628's return slot
             * (sp+0x90/sp+0x9C and sp+0x78/sp+0x84). Binding each temporary to a const reference
             * first swaps those two stack slots across 12 instructions in SearchTargets. Revisit
             * if fn_80079628 is migrated to take const Fn8040Vector3 &. */
            Fn8040Vector3 leftPlane =
                fn_80079628(m_owner.get(), &Fn8040Vector3(0.9397f, 0.0f, -0.34202f));
            searchList->KeepInCone(m_owner->m_position, leftPlane, 0.0f);

            Fn8040Vector3 rightPlane =
                fn_80079628(m_owner.get(), &Fn8040Vector3(-0.9397f, 0.0f, -0.34202f));
            searchList->KeepInCone(m_owner->m_position, rightPlane, 0.0f);

            searchList->KeepInRange(m_owner->m_position, m_owner->field_0x238->UnkSlot7());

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

void PlayerTarget::UnkSlot1() {
    PlayerTargetBase::UnkSlot1();
    m_impl->Update();
}

bool PlayerTarget::UnkSlot2() {
    return m_impl->m_flags.Test(1);
}

bool PlayerTarget::UnkSlot3() {
    return m_impl->m_flags.Test(0);
}

void PlayerTarget::UnkSlot4(const Fn8040Vector3 &position, float duration) {
    m_impl->SetOverride(position, duration);
}

Fn8040Vector3 PlayerTarget::UnkSlot5() {
    return m_impl->GetAimPos();
}

Fn8040Vector3 PlayerTarget::UnkSlot6() {
    return m_impl->GetSmoothedAimPos();
}

boost::weak_ptr<Target> PlayerTarget::UnkSlot7() {
    return m_impl->m_weaponTarget;
}

boost::weak_ptr<Target> PlayerTarget::UnkSlot8() {
    return m_impl->m_nearestTarget;
}

Fn8040Vector3 PlayerTarget::UnkSlot9(const Fn8040Vector3 &vector) {
    Fn8040Vector3 rotated;
    rotated = fn_8040D118(vector, m_impl->m_aimRotation.x);
    rotated = fn_8040D0AC(rotated, m_impl->m_aimRotation.y);
    if (fn_8006CD78(m_owner->field_0xA8.field_0x0, 0x40)) {
        return fn_80079628(m_owner.get(), &rotated);
    }
    return m_owner->field_0x198 * fn_8040D0AC(rotated, m_owner->m_rotation.y);
}

} // namespace Shadow
} // namespace Player

extern "C" Player::PlayerTargetBase *
fn_800B66A0(const boost::shared_ptr<Player::PlayerBase> &owner) {
    return new Player::Shadow::PlayerTarget(owner);
}
