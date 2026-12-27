/* Weapon::VacuumPod (class name from RTTI: "Weapon::VacuumPod", base "Weapon::WeaponVacuumBase").
 * Method and member names are inferred where not placeholders. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first).
 *
 * Preconditions (unchecked):
 * - Update, StartVacuum, StopVacuum, GetMuzzleMatrix, StartEffect, and PlayShootEffects require
 *   non-null field_0x1C with a valid frame 0 matrix (field_0x1C->GetFrameMatrix(0)).
 * - m_muzzlePos is default-constructed with unset components and populated by Update; Update must
 *   populate m_muzzlePos before any sound path (StartVacuum, OnEndVacuumObject, PlayShootEffects)
 *   reads or binds it. StartVacuum passes &m_muzzlePos to PlayLoopFollowing, which borrows it for
 *   the looping sound until m_soundHandle.Stop() removes the handle (called by StopVacuum,
 *   StartVacuum before re-binding, and ~VacuumPod).
 * - OnEndVacuumObject and PlayShootEffects require a live sound manager from
 *   AudioManager::Instance().
 * - StartEffect and PlayShootEffects pass m_owner to fn_8005E468 / fn_8005E418, whose time-scale
 * storage is the scale of the locked owner's m_frameTime (or
 *   g_gameState.frameTime.play.scale when expired).
 * - In Update, a non-expired targetWeak from FindVacuumTarget must not expire before lock(), and
 *   any non-null value locked from WeaponBase::field_0x4 must point to a Weapon::WeaponVacuumBase
 *   (static_pointer_cast does not check the type; an empty pointer is passed on as empty).
 * - Locked m_effect shared_ptrs in Update, StartEffect, StopEffect, and ~VacuumPod are dereferenced
 *   without a null check after !m_effect.expired(). */
#include <cstdio>

#include "Game/CharInfo.h"
#include "Game/EffectElement.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/MinMax.h"
#include "Game/PlayerCommands.h"
#include "Game/Target.h"
#include "Game/AudioLoopHandle.h"
#include "Game/AudioManager.h"
#include "Game/WeaponModel.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponVacuumBase.h"
#include "Game/WeaponEffect.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

class VacuumPod : public WeaponVacuumBase {
  public:
    VacuumPod(const boost::weak_ptr<CharInfo> &owner, const UnkWeaponModelDesc_8006465C *desc);
    virtual ~VacuumPod();
    virtual void Update(float dt);
    virtual void fn_8005CF64();
    virtual void fn_8005CF38();
    virtual void StartVacuum();
    virtual void StopVacuum();
    virtual void OnEndVacuumObject(int count);
    virtual void Shoot(const Vector3 *velocity);
    virtual const Matrix34 *GetMuzzleMatrix();

    void StartEffect();
    void StopEffect();
    void PlayShootEffects();

    static void Initialize();
    static void Finalize();
    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();

    static const char *s_name;

    /* 0x58 */ bool m_hidden;
    /* 0x5C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x64 */ float m_cooldown;
    /* 0x68 */ AudioLoopHandle m_soundHandle;
    /* 0x84 */ Vector3 m_muzzlePos;
};
CHECK_SIZEOF(Weapon::VacuumPod, 0x90);

const char *VacuumPod::s_name = "VacuumPod";

/* How far the pod finds objects to pull (name inferred). */
static const float s_vacuumRadius = MetersToUnits(20.0f);

static const UnkWeaponModelSubPart_80063828 s_subParts1[3] = {
    {0x71, 0, 0},
    {0x70, 0, 0},
    {0x72, 0, 2},
};

static const UnkWeaponModelSubPart_80063828 s_subParts2[3] = {
    {0x6F, 0, 0},
    {0x6F, 0, 0},
    {0x6F, 0, 0},
};

static const UnkWeaponModelPart_8006465C s_weaponParts[4] = {
    {-1, 0x2328, 0x1F, 0x60, s_subParts1, 3},
    {0x251C, -1, 0x20, 0x61, s_subParts2, 3},
    {0x26AC, -1, 0x22, -1, 0, 0},
    {0x2649, -1, 0x21, -1, 0, 0},
};

static const int s_weaponNumbers[1] = {0x2329};

static const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 4, s_weaponNumbers, 1};

static const UnkWeaponModelPart_8006465C s_itemParts[4] = {
    {-1, 0x801, 0x1F, 0x60, s_subParts1, 3},
    {0x251C, -1, 0x20, 0x61, s_subParts2, 3},
    {0x26AC, -1, 0x22, -1, 0, 0},
    {0x2649, -1, 0x21, -1, 0, 0},
};

static const int s_itemNumbers[2] = {0x2328, 0x801};

static const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 4, s_itemNumbers, 2};

VacuumPod::VacuumPod(const boost::weak_ptr<CharInfo> &owner,
                     const UnkWeaponModelDesc_8006465C *desc)
    : WeaponVacuumBase(owner, Kind::VacuumPod) {
    field_0x1C = new WeaponModel(m_owner, desc);
    m_cooldown = 0.0f;
    m_hidden = false;
}

VacuumPod::~VacuumPod() {
    if (field_0x1C != 0) {
        delete field_0x1C;
    }
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
    }
    m_soundHandle.Stop();
}

void VacuumPod::Update(float dt) {
    WeaponVacuumBase::Update(dt);

    m_muzzlePos = GetTranslation(field_0x1C->GetFrameMatrix(0));

    if (m_cooldown > 0.0f) {
        m_cooldown = Max(m_cooldown - dt, 0.0f);
    }

    if (m_flags.Test(0) && !HasHeldObject() && m_cooldown <= 0.0f) {
        boost::weak_ptr<Target> targetWeak = FindVacuumTarget(s_vacuumRadius);
        if (!targetWeak.expired()) {
            boost::shared_ptr<Target> target = targetWeak.lock();
            boost::shared_ptr<CharInfo> charInfo = target->m_info.lock();
            if (charInfo) {
                if (charInfo->GetCategory() == CharInfo::CATEGORY_PLAYER) {
                    const Matrix34 *mat = field_0x1C->GetFrameMatrix(0);
                    Vector3 toMuzzle = m_muzzlePos - charInfo->m_position;
                    Vector3 parallel;
                    Vector3 perp;
                    SplitVector(&parallel, &perp, toMuzzle,
                                mat->TransformDirection(Vector3(0.0f, 0.0f, 1.0f)));
                    float dist = parallel.Length();
                    if (dist < 4.0f) {
                        charInfo->ReceiveCommand(
                            new DamageCommand(1.0f, -toMuzzle.Normalized(), 4));
                    } else {
                        float factor = 1.0f - dist / s_vacuumRadius;
                        factor = Clamp(factor, 0.0f, 1.0f);
                        factor = 500.0f * factor + 800.0f;
                        charInfo->ReceiveCommand(
                            new AccelerateCommand(toMuzzle.Normalized() * factor, 4));
                    }
                } else {
                    boost::shared_ptr<WeaponVacuumBase> self =
                        boost::static_pointer_cast<WeaponVacuumBase>(field_0x4.lock());
                    int flag = m_flags.Test(2) ? 0 : 1;
                    charInfo->ReceiveCommand(
                        new VacuumCommand(boost::weak_ptr<Target>(target),
                                          boost::weak_ptr<WeaponVacuumBase>(self), flag));
                    m_cooldown = 0.0625f;
                }
            }
        }
    }

    if (!m_effect.expired()) {
        if (m_hidden) {
            m_effect.lock()->SetFlags(Effect::System::ELEMENT_HIDDEN);
        } else {
            m_effect.lock()->ClearFlags(Effect::System::ELEMENT_HIDDEN);
        }
    }
}

void VacuumPod::fn_8005CF64() {
    if (field_0x1C != 0) {
        field_0x1C->fn_80063130();
    }
    m_hidden = false;
}

void VacuumPod::fn_8005CF38() {
    if (field_0x1C != 0) {
        field_0x1C->fn_80063154();
    }
    m_hidden = true;
}

void VacuumPod::StartVacuum() {
    WeaponVacuumBase::StartVacuum();
    StartEffect();
    m_cooldown = 0.0f;
    field_0x1C->fn_80063258(2);
    m_soundHandle.Stop();
    m_soundHandle = PlayLoopFollowing(0x2024, &m_muzzlePos, this);
}

void VacuumPod::StopVacuum() {
    WeaponVacuumBase::StopVacuum();
    StopEffect();
    field_0x1C->fn_80063258(0);
    m_soundHandle.Stop();
}

void VacuumPod::OnEndVacuumObject(int count) {
    WeaponVacuumBase::OnEndVacuumObject(count);
    AudioManager::Instance()->Play(0x2025, &m_muzzlePos, 0, SE_OPTION_POSITION);
}

void VacuumPod::Shoot(const Vector3 *velocity) {
    WeaponVacuumBase::Shoot(velocity);
    PlayShootEffects();
}

const Matrix34 *VacuumPod::GetMuzzleMatrix() {
    return field_0x1C->GetFrameMatrix(0);
}

void VacuumPod::StartEffect() {
    m_effect = fn_8005E468(field_0x1C->GetFrameMatrix(0), 0x13E, m_owner);
    if (m_hidden && !m_effect.expired()) {
        m_effect.lock()->SetFlags(Effect::System::ELEMENT_HIDDEN);
    }
}

void VacuumPod::StopEffect() {
    if (!m_effect.expired()) {
        m_effect.lock()->SetFlags(Effect::System::ELEMENT_STOP_REQUESTED);
        m_effect.reset();
    }
}

void VacuumPod::PlayShootEffects() {
    field_0x1C->fn_80063258(1);
    fn_8005E418(field_0x1C->GetFrameMatrix(0), 0x141, m_owner);
    AudioManager::Instance()->Play(0x2027, &m_muzzlePos, 0, SE_OPTION_POSITION);
}

void VacuumPod::Initialize() {
    std::printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(0x60, REQUEST_FILE);
    RequestResourceByIndex(0x61, REQUEST_FILE);
    RequestResourceByIndex(0x1F, REQUEST_FILE);
    RequestResourceByIndex(0x20, REQUEST_FILE);
    RequestResourceByIndex(0x22, REQUEST_FILE);
    RequestResourceByIndex(0x21, REQUEST_FILE);
    RequestResourceByIndex(0x70, REQUEST_FILE);
    RequestResourceByIndex(0x71, REQUEST_FILE);
    RequestResourceByIndex(0x72, REQUEST_FILE);
    RequestResourceByIndex(0x6F, REQUEST_FILE);
    fn_8005B760(Kind::VacuumPod);
}

void VacuumPod::Finalize() {
    std::printf("%s::Finalize\n", s_name);
}

WeaponBase *VacuumPod::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new VacuumPod(owner, &s_weaponModel);
}

Item *VacuumPod::CreateItem() {
    return new Item(&s_itemModel);
}

} // namespace Weapon

GadgetTypeInfo g_vacuumPodGadgetTypeInfo = {
    Weapon::VacuumPod::s_name,
    Weapon::VacuumPod::Initialize,
    Weapon::VacuumPod::Finalize,
    0,
    0,
    0x80,
    0x00F0,
    4,
    0,
    0,
    0,
};

/* The weapon kind description (layout in WeaponItem.h). */
UnkWeaponDescription_8005B9D4 g_vacuumPodDescription = {
    Weapon::VacuumPod::s_name,
    Weapon::VacuumPod::Create,
    Weapon::VacuumPod::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    20,
    3,
    0x2003,
    0.5f,
    1.0f,
    1.0f,
};
