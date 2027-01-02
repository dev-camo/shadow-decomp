/* VacuumEgg and VacuumEggItem (class names and unnamed namespace from RTTI:
 * "@unnamed@WeaponSpecialVacuumEgg_cpp@::VacuumEgg" and
 * "@unnamed@WeaponSpecialVacuumEgg_cpp@::VacuumEggItem"). Method and member names are inferred
 * where not placeholders. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/MinMax.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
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
#include "Game/Weapon/WeaponSpecial.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace {

static const float s_vacuumRadius = MetersToUnits(20.0f);

/* The count that fills the egg and the number of items it then gives.
 * Matching workaround: an inferred function (name inferred), of which no copy is known. Two places
 * show it. CalcFillStep (USA (GUPE8P) 0x80277FF4) stays a call in its own file (0x802773B0 and
 * 0x802775FC), which the compiler does only to a function that contains a call that could be
 * expanded as well. And OnEndVacuumObject calls the inline getter GetKind (0x802776A4), which the
 * compiler expands unless the call is an argument of an expanded function; with the switch written
 * out there, 93 of its 107 words differ. Revisit when a release with a copy turns up. */
static void GetCapacity(Weapon::Kind::Id kind, int *capacity, int *itemCount) {
    switch (kind) {
    case Weapon::Kind::VacuumEgg01:
        *capacity = 20;
        *itemCount = 1;
        break;
    case Weapon::Kind::VacuumEgg02:
    default:
        *capacity = 30;
        *itemCount = 3;
        break;
    }
}

static int CalcFillStep(Weapon::Kind::Id kind, int count) {
    int capacity;
    int itemCount;
    GetCapacity(kind, &capacity, &itemCount);

    int rem = count % capacity;
    if (rem > 0) {
        return capacity - rem;
    }
    return 0;
}

class VacuumEgg : public Weapon::WeaponVacuumBase {
  public:
    VacuumEgg(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id kind,
              const WeaponModelDesc *desc);
    virtual ~VacuumEgg();
    virtual void Update(float dt);
    virtual void Show();
    virtual void Hide();
    virtual bool IsAlwaysAimed() {
        return true;
    }
    virtual void StartVacuum();
    virtual void StopVacuum();
    virtual void OnEndVacuumObject(int ammo);
    virtual void Shoot(const Vector3 *velocity);
    virtual const Matrix34 *GetMuzzleMatrix();
    virtual void SyncAmmo(int ammo);

    void UpdateScale();
    void StartEffect();
    void StopEffect();

    static Weapon::WeaponBase *Create01(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItem01();
    static Weapon::WeaponBase *Create02(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItem02();

    static const char *s_name01;
    static const char *s_name02;

    /* 0x58 */ float m_scale;
    /* 0x5C */ int m_count;
    /* 0x60 */ bool m_hidden;
    /* 0x64 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x6C */ float m_cooldown;
    /* 0x70 */ AudioLoopHandle m_soundHandle;
    /* 0x8C */ Vector3 m_muzzlePos;
};
CHECK_SIZEOF_GC(VacuumEgg, 0x98);
CHECK_SIZEOF_PS2(VacuumEgg, 0xC0);

class VacuumEggItem : public Weapon::Item {
  public:
    VacuumEggItem(const WeaponModelDesc *desc) : Weapon::Item(desc) {}
    virtual ~VacuumEggItem();
    virtual void SetAmmo(int ammo);
};
CHECK_SIZEOF(VacuumEggItem, 0x10);

const WeaponModelPartDesc s_weaponParts[2] = {
    {-1, 0x2328, WeaponFile::SPCLVACUUMEEGG_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::SPCLVACUUMEGG_EGG_DFF, -1, 0, 0},
};

const int s_weaponNodeIds[2] = {0x2329, 0x251C};

const WeaponModelDesc s_weaponModel = {s_weaponParts, 2, s_weaponNodeIds, 2};

const WeaponModelPartDesc s_itemParts[2] = {
    {-1, 0x801, WeaponFile::SPCLVACUUMEEGG_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::SPCLVACUUMEGG_EGG_DFF, -1, 0, 0},
};

const int s_itemNodeIds[2] = {0x2328, 0x801};

const WeaponModelDesc s_itemModel = {s_itemParts, 2, s_itemNodeIds, 2};

VacuumEgg::VacuumEgg(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id kind,
                     const WeaponModelDesc *desc)
    : Weapon::WeaponVacuumBase(owner, kind) {
    m_model = new WeaponModel(m_owner, desc);
    m_scale = 1.0f;
    m_count = 0;
    m_cooldown = 0.0f;
    m_hidden = false;
}

VacuumEgg::~VacuumEgg() {
    if (m_model) {
        delete m_model;
    }
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
    }
    m_soundHandle.Stop();
}

void VacuumEgg::Update(float dt) {
    Weapon::WeaponVacuumBase::Update(dt);

    if (m_model) {
        m_muzzlePos = GetTranslation(m_model->GetFrameMatrix(0));
    }

    if (m_cooldown > 0.0f) {
        m_cooldown = Max(m_cooldown - dt, 0.0f);
    }

    if (m_flags.Test(FLAG_VACUUMING) && !HasHeldObject() && m_cooldown <= 0.0f) {
        boost::weak_ptr<Target> targetWeak = FindVacuumTarget(s_vacuumRadius);

        if (m_cooldown > 0.0f) {
            m_cooldown = Max(m_cooldown - dt, 0.0f);
        }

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
                    if (dist < 7.0f) {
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
                    boost::shared_ptr<Weapon::WeaponVacuumBase> self =
                        boost::static_pointer_cast<Weapon::WeaponVacuumBase>(m_self.lock());
                    int ammo = m_flags.Test(FLAG_UNLIMITED_AMMO) ? 0 : 1;
                    charInfo->ReceiveCommand(
                        new VacuumCommand(boost::weak_ptr<Target>(target),
                                          boost::weak_ptr<Weapon::WeaponVacuumBase>(self), ammo));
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

void VacuumEgg::Show() {
    if (m_model) {
        m_model->Show();
    }
    m_hidden = false;
}

void VacuumEgg::Hide() {
    if (m_model) {
        m_model->Hide();
    }
    m_hidden = true;
}

void VacuumEgg::StartVacuum() {
    Weapon::WeaponVacuumBase::StartVacuum();
    StartEffect();
    m_cooldown = 0.0f;
    m_soundHandle.Stop();
    m_soundHandle = PlayLoopFollowing(SE_SY42_VACUM1, &m_muzzlePos, this);
}

void VacuumEgg::StopVacuum() {
    Weapon::WeaponVacuumBase::StopVacuum();
    StopEffect();
    m_soundHandle.Stop();
}

void VacuumEgg::OnEndVacuumObject(int ammo) {
    Weapon::WeaponVacuumBase::OnEndVacuumObject(ammo);
    AudioManager::Instance()->Play(SE_SY43_VACUM2, &m_muzzlePos, 0, SE_OPTION_POSITION);

    int capacity;
    int itemCount;
    GetCapacity(GetKind(), &capacity, &itemCount);

    m_count += ammo;
    if (m_count >= capacity) {
        m_count -= capacity;
        boost::shared_ptr<CharInfo> owner = GetOwner().lock();
        if (owner) {
            for (int i = 0; i < itemCount; ++i) {
                owner->ReceiveCommand(new Player::GetItemCommand(ITEM_1UP, 1, true, 4));
            }
            AudioManager::Instance()->Play(SE_SY44_VACUM3, &m_muzzlePos, 0, SE_OPTION_POSITION);
            Weapon::PlayEffect(m_model->GetFrameMatrix(1), COMMON_EFFECT_SMOKE, owner);
        }
    }

    UpdateScale();
}

void VacuumEgg::Shoot(const Vector3 *velocity) {
    Weapon::WeaponVacuumBase::Shoot(velocity);
}

const Matrix34 *VacuumEgg::GetMuzzleMatrix() {
    return m_model->GetFrameMatrix(0);
}

void VacuumEgg::SyncAmmo(int ammo) {
    m_count = CalcFillStep(m_kind, ammo);
    UpdateScale();
}

void VacuumEgg::UpdateScale() {
    m_scale = 0.08f * m_count + 1.0f;
    Vector3 scale(m_scale, m_scale, m_scale);
    m_model->SetPartScale(1, &scale);
}

void VacuumEgg::StartEffect() {
    m_effect =
        Weapon::PlayEffectFollowing(m_model->GetFrameMatrix(0), COMMON_EFFECT_BK_VACUUM_A, m_owner);
    if (m_hidden && !m_effect.expired()) {
        m_effect.lock()->Hide();
    }
}

void VacuumEgg::StopEffect() {
    if (!m_effect.expired()) {
        m_effect.lock()->SetStopRequested();
        m_effect.reset();
    }
}

VacuumEggItem::~VacuumEggItem() {}

void VacuumEggItem::SetAmmo(int ammo) {
    m_ammo = ammo;
    int step = CalcFillStep(m_kind, ammo);
    float s = 1.0f + 0.08f * step;
    Vector3 scale(s, s, s);
    m_model->SetPartScale(1, &scale);
}

} // namespace

namespace WeaponSpecialVacuumEgg {

void Initialize() {
    RequestResourceByIndex(WeaponFile::SPCLVACUUMEEGG_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::SPCLVACUUMEGG_EGG_DFF, REQUEST_FILE);
    Weapon::SetAvailable(Weapon::Kind::VacuumEgg01);
    Weapon::SetAvailable(Weapon::Kind::VacuumEgg02);
}

void Finalize() {}

} // namespace WeaponSpecialVacuumEgg

namespace {

const char *VacuumEgg::s_name01 = "VacuumEgg01";

Weapon::WeaponBase *VacuumEgg::Create01(const boost::weak_ptr<CharInfo> &owner) {
    return new VacuumEgg(owner, Weapon::Kind::VacuumEgg01, &s_weaponModel);
}

Weapon::Item *VacuumEgg::CreateItem01() {
    return new VacuumEggItem(&s_itemModel);
}

} // namespace

Weapon::Description g_vacuumEgg01Description = {
    VacuumEgg::s_name01,
    VacuumEgg::Create01,
    VacuumEgg::CreateItem01,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    20,
    3,
    SE_WV02_GETWEAPON3,
    0.5f,
    1.0f,
    1.0f,
};

namespace {

const char *VacuumEgg::s_name02 = "VacuumEgg02";

Weapon::WeaponBase *VacuumEgg::Create02(const boost::weak_ptr<CharInfo> &owner) {
    return new VacuumEgg(owner, Weapon::Kind::VacuumEgg02, &s_weaponModel);
}

Weapon::Item *VacuumEgg::CreateItem02() {
    return new VacuumEggItem(&s_itemModel);
}

} // namespace

Weapon::Description g_vacuumEgg02Description = {
    VacuumEgg::s_name02,
    VacuumEgg::Create02,
    VacuumEgg::CreateItem02,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    30,
    3,
    SE_WV02_GETWEAPON3,
    0.5f,
    1.0f,
    1.0f,
};
