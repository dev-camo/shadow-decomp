/* VacuumObject, its hidden implementation object (VacuumObjectImpl) and VacuumObjectTask (classes
 * described in VacuumObject.h and below). File name inferred from the class name.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Common/VacuumObject.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharInfo.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectUtility.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/System/BitSet.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Weapon/WeaponVacuumBase.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

/* The hidden state of an object being pulled in, kept by VacuumObject in m_impl (name inferred; no
 * RTTI). It keeps the alternative pull sources supplied by VacuumCommand (either m_weapon or
 * m_charInfo) and moves an offset relative to m_matrix towards the matrix's origin while spinning
 * it (behaviour and member/method names inferred from the functions below). */
class VacuumObjectImpl {
  public:
    VacuumObjectImpl(VacuumObject::Kind kind);
    ~VacuumObjectImpl();
    /* Sets m_offset to position in m_matrix space (through its inverse), clears m_velocity,
     * records m_initialDistance and restarts the spin. */
    void SetPosition(const Vector3 *position);
    /* Stops the spin and lets it speed up again, in the direction that m_offset.x selects. */
    void StartSpin();
    /* Returns the object's world position: m_offset transformed by m_matrix. */
    Vector3 GetPosition();
    /* Spins m_offset and m_velocity and pulls m_offset towards the origin for dt seconds; sets
     * VacuumObject::FLAG_ARRIVED in m_flags on arrival. */
    void Update(float dt);
    /* True while m_weapon or m_charInfo has not expired. */
    bool IsValid();
    /* Returns m_charInfo while live, otherwise m_weapon's owner while live, otherwise empty. */
    boost::weak_ptr<CharInfo> GetOwner();

    /* 0x00 */ VacuumObject::Kind m_kind;
    /* 0x04 */ boost::weak_ptr<Weapon::WeaponVacuumBase> m_weapon; /* VacuumCommand::m_weapon */
    /* 0x0C */ boost::weak_ptr<CharInfo> m_charInfo;               /* VacuumCommand::m_charInfo */
    /* 0x14 */ int m_ammo; /* VacuumCommand::m_ammo, passed on to the weapon */
    /* 0x18 */ Matrix34 m_matrix;
    /* 0x48 */ Vector3 m_offset;
    /* 0x54 */ Vector3 m_velocity;
    /* 0x60 */ float m_spinRate;        /* spin rate in radians per second */
    /* 0x64 */ float m_spinAccel;       /* change of the spin rate in degrees per second squared */
    /* 0x68 */ float m_initialDistance; /* m_offset length when SetPosition set it */
    /* 0x6C */ Angle3 m_rotation;
    /* 0x78 */ BitSet32 m_flags;
    /* 0x7C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
};
CHECK_SIZEOF_GC(VacuumObjectImpl, 0x84);
CHECK_SIZEOF_PS2(VacuumObjectImpl, 0xB0);

/* Target shrunk size (3.5) and spin rate (-1080 deg/s in radians) for vacuumed models (see
 * VacuumObject.h; names inferred). */
const float g_vacuumTargetSize = 3.5f;
const float g_vacuumSpinRate = DegreesToRadians(-1080.0f);
/* The magnitudes of the pull towards the origin in VacuumObjectImpl::Update while m_charInfo is
 * live and after it has expired (names and purpose inferred). */
static const float s_pullAccelWithCharInfo = MetersToUnits(150.0f);
static const float s_pullAccelWithoutCharInfo = MetersToUnits(600.0f);

VacuumObjectImpl::VacuumObjectImpl(VacuumObject::Kind kind) : m_kind(kind) {
    //! @bug The direction of the spin is chosen from m_offset.x before anything has written
    //! m_offset; SetPosition sets the offset and chooses again before the spin is used.
#ifndef SHADOW_MATCHING
    m_offset.Clear();
#endif
    m_velocity.Clear();
    StartSpin();
}

VacuumObjectImpl::~VacuumObjectImpl() {}

void VacuumObjectImpl::SetPosition(const Vector3 *position) {
    Matrix34 inverse = m_matrix.Inverse();
    m_offset = inverse * *position;
    m_velocity.Clear();
    m_initialDistance = m_offset.Length();
    StartSpin();
}

Vector3 VacuumObjectImpl::GetPosition() {
    return m_matrix * m_offset;
}

void VacuumObjectImpl::Update(float dt) {
    bool arrived = false;
    if (!m_charInfo.expired()) {
        m_spinRate += DegreesToRadians(m_spinAccel * dt);
        m_offset = RotateY(m_offset, m_spinRate * dt);
        m_velocity = RotateY(m_velocity, m_spinRate * dt);
        Vector3 acceleration = -m_offset.Normalized() * s_pullAccelWithCharInfo;
        IntegrateMotion(&m_offset, &m_velocity, &acceleration, 20.0f, dt);
        if (m_offset.LengthSquared() < 4.0f) {
            arrived = true;
        }
    } else {
        m_spinRate += DegreesToRadians(m_spinAccel * dt);
        m_offset = RotateZ(m_offset, m_spinRate * dt);
        m_velocity = RotateZ(m_velocity, m_spinRate * dt);
        Vector3 acceleration = -(m_offset + Vector3(m_offset.x, m_offset.y, 0.0f)).Normalized() *
                               s_pullAccelWithoutCharInfo;
        IntegrateMotion(&m_offset, &m_velocity, &acceleration, 20.0f, dt);
        if (m_offset.z < 0.0f) {
            arrived = true;
        }
    }
    if (arrived) {
        m_offset.Clear();
        m_velocity.Clear();
        m_flags.Set(VacuumObject::FLAG_ARRIVED);
    }
}

/* Matching workaround: this function is inferred. The linked image has no copy of it, only its code
 * at the end of the constructor and of SetPosition, and the same holds for the PS2 release
 * (SLUS-21261) and the North American Xbox release. Its constants 0, -1750 and 1750 (USA (GUPE8P)
 * 0x805F72C0-0x805F72C8) stand in .sdata2 before the 180, 20 and 4 of Update. The compiler creates
 * constants function by function, beginning with the last one of the file, so they belong to a
 * function defined after Update. Revisit if a build with a copy turns up. */
void VacuumObjectImpl::StartSpin() {
    m_spinRate = 0.0f;
    m_spinAccel = m_offset.x >= 0.0f ? -1750.0f : 1750.0f;
}

bool VacuumObjectImpl::IsValid() {
    if (!m_weapon.expired()) {
        return true;
    } else if (!m_charInfo.expired()) {
        return true;
    }
    return false;
}

boost::weak_ptr<CharInfo> VacuumObjectImpl::GetOwner() {
    if (!m_charInfo.expired()) {
        return m_charInfo;
    } else if (!m_weapon.expired()) {
        boost::shared_ptr<Weapon::WeaponBase> weapon = m_weapon.lock();
        return weapon->GetOwner();
    }
    return boost::weak_ptr<CharInfo>();
}

VacuumObject::VacuumObject(Kind kind, VacuumCommand *command) : m_impl(new VacuumObjectImpl(kind)) {
    m_impl->m_weapon = command->m_weapon;
    m_impl->m_charInfo = command->m_charInfo;
    m_impl->m_ammo = command->m_ammo;
    m_impl->m_matrix = GetTargetMatrix();
}

VacuumObject::~VacuumObject() {
    if (!m_impl->m_effect.expired()) {
        m_impl->m_effect.lock()->RequestStop();
    }
}

void VacuumObject::SetPosition(const Vector3 *position) {
    m_impl->SetPosition(position);
}

Vector3 VacuumObject::GetPosition() {
    return m_impl->GetPosition();
}

void VacuumObject::SetRotation(const Angle3 *rotation) {
    m_impl->m_rotation = *rotation;
}

Angle3 VacuumObject::GetRotation() {
    return m_impl->m_rotation;
}

void VacuumObject::Update(float dt) {
    m_impl->m_matrix = GetTargetMatrix();
    m_impl->Update(dt);
    if (!m_impl->m_effect.expired()) {
        m_impl->m_effect.lock()->SetBasePosition(GetPosition());
    }
}

void VacuumObject::Shoot(const Vector3 *velocity) {}

void VacuumObject::OnArrived() {}

void VacuumObject::SetEffect(int effect) {
    if (!m_impl->m_effect.expired()) {
        m_impl->m_effect.lock()->RequestStop();
        m_impl->m_effect.reset();
    }
    m_impl->m_effect = LaunchEffect(EFFECT_LAUNCHER_COMMON, effect, 0);
}

BitSet32 *VacuumObject::GetFlags() {
    return &m_impl->m_flags;
}

VacuumObject::Kind VacuumObject::GetKind() {
    return m_impl->m_kind;
}

bool VacuumObject::IsValid() {
    return m_impl->IsValid();
}

boost::weak_ptr<CharInfo> VacuumObject::GetOwner() {
    return m_impl->GetOwner();
}

const boost::weak_ptr<Weapon::WeaponVacuumBase> &VacuumObject::GetWeapon() {
    return m_impl->m_weapon;
}

float VacuumObject::GetProgress() {
    return 1.0f - m_impl->m_offset.Length() / m_impl->m_initialDistance;
}

Matrix34 *VacuumObject::GetMatrix() {
    return &m_impl->m_matrix;
}

Matrix34 VacuumObject::GetDefaultTargetMatrix() {
    if (!m_impl->m_weapon.expired()) {
        return *m_impl->m_weapon.lock()->GetMuzzleMatrix();
    } else if (!m_impl->m_charInfo.expired()) {
        boost::shared_ptr<CharInfo> charInfo = m_impl->m_charInfo.lock();
        return GetRotatedMatrix(Matrix34::Translation(charInfo->m_position), &charInfo->m_rotation,
                                charInfo->m_rotateOrder);
    }
    //! @bug When both the weapon and the character info have expired, the function returns
    //! without writing its result, and the callers copy whatever the result holds.
#ifndef SHADOW_MATCHING
    return g_identityMatrix;
#endif
}

Matrix34 VacuumObject::GetTargetMatrix() {
    return GetDefaultTargetMatrix();
}

VacuumObject::Kind SelectAbsorbVacuumKind(VacuumCommand *command) {
    return VacuumObject::KIND_ABSORB;
}

VacuumObject::Kind SelectHoldableVacuumKind(VacuumCommand *command) {
    if (!command->m_weapon.expired()) {
        boost::shared_ptr<Weapon::WeaponVacuumBase> weapon = command->m_weapon.lock();
        switch (weapon->GetKind()) {
        case Weapon::Kind::VacuumEgg01:
        case Weapon::Kind::VacuumEgg02:
            return VacuumObject::KIND_ABSORB;
        }
    }
    return VacuumObject::KIND_HOLD;
}

VacuumObjectTask::VacuumObjectTask(const boost::shared_ptr<VacuumObject> &object)
    : Task(TaskManager::Instance()->GetTaskRoot(TaskRoot::Player)), m_object(object) {
    m_name = "VacuumObject";
    boost::weak_ptr<Weapon::WeaponVacuumBase> weak = m_object->GetWeapon();
    if (!weak.expired()) {
        boost::shared_ptr<Weapon::WeaponVacuumBase> weapon = weak.lock();
        switch (m_object->GetKind()) {
        case VacuumObject::KIND_ABSORB_UNTRACKED:
            break;
        case VacuumObject::KIND_ABSORB:
            weapon->AddVacuumingObjectCount(1);
            weapon->OnStartVacuumObject(m_object->m_impl->m_ammo);
            break;
        case VacuumObject::KIND_HOLD:
            weapon->SetHeldObject(m_object);
            weapon->OnStartVacuumObject(m_object->m_impl->m_ammo);
            break;
        }
    }
}

VacuumObjectTask::~VacuumObjectTask() {
    boost::weak_ptr<Weapon::WeaponVacuumBase> weak = m_object->GetWeapon();
    if (!weak.expired()) {
        boost::shared_ptr<Weapon::WeaponVacuumBase> weapon = weak.lock();
        switch (m_object->GetKind()) {
        case VacuumObject::KIND_ABSORB_UNTRACKED:
            break;
        case VacuumObject::KIND_ABSORB:
            weapon->AddVacuumingObjectCount(-1);
            weapon->OnEndVacuumObject(m_object->m_impl->m_ammo);
            break;
        case VacuumObject::KIND_HOLD:
            weapon->SetHeldObject(boost::weak_ptr<VacuumObject>());
            weapon->OnEndVacuumObject(m_object->m_impl->m_ammo);
            break;
        }
    }
}

void VacuumObjectTask::Update(float dt) {
    if (!m_object->IsValid()) {
        Finish();
        return;
    }
    switch (m_object->GetKind()) {
    case VacuumObject::KIND_ABSORB_UNTRACKED:
    case VacuumObject::KIND_ABSORB:
        if (m_object->GetFlags()->Test(VacuumObject::FLAG_ARRIVED)) {
            m_object->OnArrived();
            Finish();
            return;
        }
        break;
    case VacuumObject::KIND_HOLD:
        if (m_object->GetFlags()->Test(VacuumObject::FLAG_ARRIVED) &&
            !m_object->GetFlags()->Test(VacuumObject::FLAG_ARRIVAL_SE_REQUESTED)) {
            m_object->GetFlags()->Set(VacuumObject::FLAG_ARRIVAL_SE_REQUESTED);
            Vector3 position = m_object->GetPosition();
            AudioManager::Instance()->Play(SE_WV38_VPSTUCK, &position, 0, SE_OPTION_POSITION);
        }
        if (m_object->GetFlags()->Test(VacuumObject::FLAG_SHOT)) {
            Finish();
            return;
        }
        break;
    }
    m_object->Update(dt);
}
