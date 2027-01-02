/* Weapon::VacuumPod (class name from RTTI: "Weapon::VacuumPod", base "Weapon::WeaponVacuumBase").
 * Method and member names are inferred where not placeholders. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first).
 *
 * m_muzzlePos is unset until the first Update, so Update has to come before the first sound
 * (StartVacuum, OnEndVacuumObject, PlayShootEffects). The looping sound of StartVacuum follows
 * m_muzzlePos until m_soundHandle.Stop() ends it. */
#include <cstdio>

#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/MinMax.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Common/Target.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Weapon/WeaponFile.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Weapon/WeaponItem.h"
#include "Game/Weapon/WeaponVacuumBase.h"
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

class VacuumPod : public WeaponVacuumBase {
  public:
    VacuumPod(const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *desc);
    virtual ~VacuumPod();
    virtual void Update(float dt);
    virtual void Show();
    virtual void Hide();
    virtual void StartVacuum();
    virtual void StopVacuum();
    virtual void OnEndVacuumObject(int ammo);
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
CHECK_SIZEOF_GC(Weapon::VacuumPod, 0x90);
CHECK_SIZEOF_PS2(Weapon::VacuumPod, 0xB0);

/* How far the pod finds objects to pull (name inferred). */
static const float s_vacuumRadius = MetersToUnits(20.0f);

const char *VacuumPod::s_name = "VacuumPod";

static const WeaponModelMotionDesc s_motions1[3] = {
    {WeaponFile::BKVP00_ANM_USUAL_MTN, 0, 0},
    {WeaponFile::BKVP00_ANM_SHOT_MTN, 0, 0},
    {WeaponFile::BKVP00_ANM_VACUUM_MTN, 0, 2},
};

static const WeaponModelMotionDesc s_motions2[3] = {
    {WeaponFile::BKVP00CORE_ANM_PUMP_MTN, 0, 0},
    {WeaponFile::BKVP00CORE_ANM_PUMP_MTN, 0, 0},
    {WeaponFile::BKVP00CORE_ANM_PUMP_MTN, 0, 0},
};

static const WeaponModelPartDesc s_weaponParts[4] = {
    {-1, 0x2328, WeaponFile::BKVP00_DFF, WeaponFile::BKVP00_BON, s_motions1, 3},
    {0x251C, -1, WeaponFile::BKVP00CORE_DFF, WeaponFile::BKVP00CORE_BON, s_motions2, 3},
    {0x26AC, -1, WeaponFile::BKVP00LIGHT_DFF, -1, 0, 0},
    {0x2649, -1, WeaponFile::BKVP00COVERMDLB_DFF, -1, 0, 0},
};

static const int s_weaponNodeIds[1] = {0x2329};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 4, s_weaponNodeIds, 1};

static const WeaponModelPartDesc s_itemParts[4] = {
    {-1, 0x801, WeaponFile::BKVP00_DFF, WeaponFile::BKVP00_BON, s_motions1, 3},
    {0x251C, -1, WeaponFile::BKVP00CORE_DFF, WeaponFile::BKVP00CORE_BON, s_motions2, 3},
    {0x26AC, -1, WeaponFile::BKVP00LIGHT_DFF, -1, 0, 0},
    {0x2649, -1, WeaponFile::BKVP00COVERMDLB_DFF, -1, 0, 0},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 4, s_itemNodeIds, 2};

VacuumPod::VacuumPod(const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *desc)
    : WeaponVacuumBase(owner, Kind::VacuumPod) {
    m_model = new WeaponModel(m_owner, desc);
    m_cooldown = 0.0f;
    m_hidden = false;
}

VacuumPod::~VacuumPod() {
    if (m_model) {
        delete m_model;
    }
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
    }
    m_soundHandle.Stop();
}

void VacuumPod::Update(float dt) {
    WeaponVacuumBase::Update(dt);

    m_muzzlePos = GetTranslation(m_model->GetFrameMatrix(0));

    if (m_cooldown > 0.0f) {
        m_cooldown = Max(m_cooldown - dt, 0.0f);
    }

    if (m_flags.Test(FLAG_VACUUMING) && !HasHeldObject() && m_cooldown <= 0.0f) {
        boost::weak_ptr<Target> targetWeak = FindVacuumTarget(s_vacuumRadius);
        if (!targetWeak.expired()) {
            boost::shared_ptr<Target> target = targetWeak.lock();
            boost::shared_ptr<CharInfo> charInfo = target->GetInfo().lock();
            if (charInfo) {
                if (charInfo->GetCategory() == CharInfo::CATEGORY_PLAYER) {
                    const Matrix34 *mat = m_model->GetFrameMatrix(0);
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
                        boost::static_pointer_cast<WeaponVacuumBase>(m_self.lock());
                    int ammo = m_flags.Test(FLAG_UNLIMITED_AMMO) ? 0 : 1;
                    charInfo->ReceiveCommand(
                        new VacuumCommand(boost::weak_ptr<Target>(target),
                                          boost::weak_ptr<WeaponVacuumBase>(self), ammo));
                    m_cooldown = 0.0625f;
                }
            }
        }
    }

    if (!m_effect.expired()) {
        if (m_hidden) {
            m_effect.lock()->Hide();
        } else {
            m_effect.lock()->Show();
        }
    }
}

void VacuumPod::Show() {
    if (m_model) {
        m_model->Show();
    }
    m_hidden = false;
}

void VacuumPod::Hide() {
    if (m_model) {
        m_model->Hide();
    }
    m_hidden = true;
}

void VacuumPod::StartVacuum() {
    WeaponVacuumBase::StartVacuum();
    StartEffect();
    m_cooldown = 0.0f;
    m_model->SetMotion(2);
    m_soundHandle.Stop();
    m_soundHandle = PlayLoopFollowing(SE_WV36_VPABSORB, &m_muzzlePos, this);
}

void VacuumPod::StopVacuum() {
    WeaponVacuumBase::StopVacuum();
    StopEffect();
    m_model->SetMotion(0);
    m_soundHandle.Stop();
}

void VacuumPod::OnEndVacuumObject(int ammo) {
    WeaponVacuumBase::OnEndVacuumObject(ammo);
    AudioManager::Instance()->Play(SE_WV37_VPSWALLOW, &m_muzzlePos, 0, SE_OPTION_POSITION);
}

void VacuumPod::Shoot(const Vector3 *velocity) {
    WeaponVacuumBase::Shoot(velocity);
    PlayShootEffects();
}

const Matrix34 *VacuumPod::GetMuzzleMatrix() {
    return m_model->GetFrameMatrix(0);
}

void VacuumPod::StartEffect() {
    m_effect = PlayEffectFollowing(m_model->GetFrameMatrix(0), COMMON_EFFECT_BK_VACUUM_A, m_owner);
    if (m_hidden && !m_effect.expired()) {
        m_effect.lock()->Hide();
    }
}

void VacuumPod::StopEffect() {
    if (!m_effect.expired()) {
        m_effect.lock()->SetStopRequested();
        m_effect.reset();
    }
}

void VacuumPod::PlayShootEffects() {
    m_model->SetMotion(1);
    PlayEffect(m_model->GetFrameMatrix(0), COMMON_EFFECT_BK_VACUUM_B, m_owner);
    AudioManager::Instance()->Play(SE_WV39_VPSHOT, &m_muzzlePos, 0, SE_OPTION_POSITION);
}

void VacuumPod::Initialize() {
    std::printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::BKVP00_BON, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKVP00CORE_BON, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKVP00_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKVP00CORE_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKVP00LIGHT_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKVP00COVERMDLB_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKVP00_ANM_SHOT_MTN, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKVP00_ANM_USUAL_MTN, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKVP00_ANM_VACUUM_MTN, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKVP00CORE_ANM_PUMP_MTN, REQUEST_FILE);
    SetAvailable(Kind::VacuumPod);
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

Weapon::Description g_vacuumPodDescription = {
    Weapon::VacuumPod::s_name,
    Weapon::VacuumPod::Create,
    Weapon::VacuumPod::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    20,
    3,
    SE_WV03_GETWEAPON4,
    0.5f,
    1.0f,
    1.0f,
};
