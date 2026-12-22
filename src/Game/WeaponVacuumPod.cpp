/* Weapon::VacuumPod (class name from RTTI: "Weapon::VacuumPod", base "Weapon::WeaponVacuumBase").
 * Method and member names are inferred where not placeholders. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first).
 *
 * Preconditions (unchecked):
 * - Update, fn_80239CEC, fn_80239CAC, fn_80277620, StartEffect, and PlayShootEffects require
 *   non-null field_0x1C with a valid frame 0 matrix (fn_80063234(field_0x1C, 0)).
 * - m_muzzlePos is default-constructed with unset components and populated by Update; Update must
 *   populate m_muzzlePos before any sound path (fn_80239CEC, fn_80239C8C, PlayShootEffects) reads
 *   or binds it. fn_80239CEC passes &m_muzzlePos to fn_801D3DC8, which borrows it for the looping
 *   sound until m_soundHandle.fn_801D455C() removes the handle (called by fn_80239CAC, fn_80239CEC
 *   before re-binding, and ~VacuumPod).
 * - fn_80239C8C and PlayShootEffects require a live sound manager from
 *   UnkSoundManagerSingleton_80053164::Instance().
 * - StartEffect and PlayShootEffects pass m_owner to fn_8005E468 / fn_8005E418, whose time-scale
 *   storage is borrowed from the locked owner's field_0x60 + 1 (or
 *   lbl_8057D6A0.field_0xC.field_0x10 when expired).
 * - In Update, a non-expired targetWeak from fn_80239604 must not expire before lock(), and any
 *   non-null value locked from WeaponBase::field_0x4 must point to a Weapon::WeaponVacuumBase
 *   (static_pointer_cast does not check the type; an empty pointer is passed on as empty).
 * - Locked m_effect shared_ptrs in Update, StartEffect, StopEffect, and ~VacuumPod are
 *   dereferenced without a null check after !m_effect.expired(). */
#include <cstdio>

#include "Game/CharInfo.h"
#include "Game/EffectElement.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MinMax.h"
#include "Game/PlayerCommands.h"
#include "Game/Target.h"
#include "Game/UnkSoundHandle_801D3DC8.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWeaponModel_800631FC.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponVacuumBase.h"
#include "Game/fn_8005E418.h"
#include "Game/fn_8006_resource_list.h"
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
    virtual void fn_80239CEC();
    virtual void fn_80239CAC();
    virtual void fn_80239C8C(int count);
    virtual void fn_80239A34(const Fn8040Vector3 *position);
    virtual const Fn8040Matrix34 *fn_80277620();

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
    /* 0x68 */ UnkSoundHandle_801D3DC8 m_soundHandle;
    /* 0x84 */ Fn8040Vector3 m_muzzlePos;
};
CHECK_SIZEOF(Weapon::VacuumPod, 0x90);

const char *VacuumPod::s_name = "VacuumPod";

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the startup-initialized 200.0f
 * vacuum radius in __sinit (same pattern as WeaponSpecialVacuumEgg.cpp). Revisit when the original
 * startup float initializer is identified. */
static float s_vacuumRadius = UnkStartupFloat_800E2570(200.0f).value;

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
    : WeaponVacuumBase(owner, 0x18) {
    field_0x1C = new UnkWeaponModel_800631FC(m_owner, desc);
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
    m_soundHandle.fn_801D455C();
}

void VacuumPod::Update(float dt) {
    WeaponVacuumBase::Update(dt);

    m_muzzlePos = fn_8040FB08(fn_80063234(field_0x1C, 0));

    if (m_cooldown > 0.0f) {
        m_cooldown = Max(m_cooldown - dt, 0.0f);
    }

    if (field_0x38.Test(0) && !fn_80239E5C() && m_cooldown <= 0.0f) {
        boost::weak_ptr<Target> targetWeak = fn_80239604(s_vacuumRadius);
        if (!targetWeak.expired()) {
            boost::shared_ptr<Target> target = targetWeak.lock();
            boost::shared_ptr<CharInfo> charInfo = target->m_info.lock();
            if (charInfo) {
                if (charInfo->field_0x5C == 1) {
                    const Fn8040Matrix34 *mat = fn_80063234(field_0x1C, 0);
                    Fn8040Vector3 toMuzzle = fn_8040CD74(&m_muzzlePos, &charInfo->m_position);
                    Fn8040Vector3 parallel;
                    Fn8040Vector3 perp;
                    fn_8040F990(&parallel, &perp, toMuzzle,
                                fn_8040B618(*mat, Fn8040Vector3(0.0f, 0.0f, 1.0f)));
                    float dist = fn_8040CF50(parallel);
                    if (dist < 4.0f) {
                        charInfo->fn_801DC980(
                            new DamageCommand(1.0f, fn_80016284(fn_8040CEE8(toMuzzle)), 4));
                    } else {
                        float factor = 1.0f - dist / s_vacuumRadius;
                        factor = Clamp(factor, 0.0f, 1.0f);
                        factor = 500.0f * factor + 800.0f;
                        charInfo->fn_801DC980(
                            new AccelerateCommand(fn_8040CEE8(toMuzzle) * factor, 4));
                    }
                } else {
                    boost::shared_ptr<WeaponVacuumBase> self =
                        boost::static_pointer_cast<WeaponVacuumBase>(field_0x4.lock());
                    int flag = field_0x38.Test(2) ? 0 : 1;
                    charInfo->fn_801DC980(new VacuumCommand(boost::weak_ptr<Target>(target),
                                                            boost::weak_ptr<WeaponVacuumBase>(self),
                                                            flag));
                    m_cooldown = 0.0625f;
                }
            }
        }
    }

    if (!m_effect.expired()) {
        if (m_hidden) {
            m_effect.lock()->SetFlags(Effect::System::ELEMENT_FLAG_8);
        } else {
            m_effect.lock()->ClearFlags(Effect::System::ELEMENT_FLAG_8);
        }
    }
}

void VacuumPod::fn_8005CF64() {
    if (field_0x1C != 0) {
        fn_80063130(field_0x1C);
    }
    m_hidden = false;
}

void VacuumPod::fn_8005CF38() {
    if (field_0x1C != 0) {
        fn_80063154(field_0x1C);
    }
    m_hidden = true;
}

void VacuumPod::fn_80239CEC() {
    WeaponVacuumBase::fn_80239CEC();
    StartEffect();
    m_cooldown = 0.0f;
    fn_80063258(field_0x1C, 2);
    m_soundHandle.fn_801D455C();
    m_soundHandle = fn_801D3DC8(0x2024, &m_muzzlePos, this);
}

void VacuumPod::fn_80239CAC() {
    WeaponVacuumBase::fn_80239CAC();
    StopEffect();
    fn_80063258(field_0x1C, 0);
    m_soundHandle.fn_801D455C();
}

void VacuumPod::fn_80239C8C(int count) {
    WeaponVacuumBase::fn_80239C8C(count);
    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x2025, &m_muzzlePos, 0, 1);
}

void VacuumPod::fn_80239A34(const Fn8040Vector3 *position) {
    WeaponVacuumBase::fn_80239A34(position);
    PlayShootEffects();
}

const Fn8040Matrix34 *VacuumPod::fn_80277620() {
    return fn_80063234(field_0x1C, 0);
}

void VacuumPod::StartEffect() {
    m_effect = fn_8005E468(fn_80063234(field_0x1C, 0), 0x13E, m_owner);
    if (m_hidden && !m_effect.expired()) {
        m_effect.lock()->SetFlags(Effect::System::ELEMENT_FLAG_8);
    }
}

void VacuumPod::StopEffect() {
    if (!m_effect.expired()) {
        m_effect.lock()->SetFlags(Effect::System::ELEMENT_STOP_REQUESTED);
        m_effect.reset();
    }
}

void VacuumPod::PlayShootEffects() {
    fn_80063258(field_0x1C, 1);
    fn_8005E418(fn_80063234(field_0x1C, 0), 0x141, m_owner);
    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x2027, &m_muzzlePos, 0, 1);
}

void VacuumPod::Initialize() {
    std::printf("%s::Initialize\n", s_name);
    fn_8006B50C(0x60, 0);
    fn_8006B50C(0x61, 0);
    fn_8006B50C(0x1F, 0);
    fn_8006B50C(0x20, 0);
    fn_8006B50C(0x22, 0);
    fn_8006B50C(0x21, 0);
    fn_8006B50C(0x70, 0);
    fn_8006B50C(0x71, 0);
    fn_8006B50C(0x72, 0);
    fn_8006B50C(0x6F, 0);
    fn_8005B760(0x18);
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

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the startup-initialized 1.0f and
 * 5.0f fields in g_vacuumPodDescription (same pattern as WeaponSpecialOmochaoGun.cpp). Revisit
 * when the original initializer is found. */
UnkWeaponDescription_8005B9D4 g_vacuumPodDescription = {
    Weapon::VacuumPod::s_name,
    Weapon::VacuumPod::Create,
    Weapon::VacuumPod::CreateItem,
    0,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    20,
    3,
    0x2003,
    0.5f,
    1.0f,
    1.0f,
};
