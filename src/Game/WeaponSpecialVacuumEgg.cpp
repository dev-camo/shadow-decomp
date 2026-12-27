/* VacuumEgg and VacuumEggItem (class names and unnamed namespace from RTTI:
 * "@unnamed@WeaponSpecialVacuumEgg_cpp@::VacuumEgg" and
 * "@unnamed@WeaponSpecialVacuumEgg_cpp@::VacuumEggItem"). Method and member names are inferred
 * where not placeholders. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). Requirements (unchecked): VacuumEgg::StartEffect, GetMuzzleMatrix,
 * UpdateScale, OnEndVacuumObject (when owner locks), and Update (when the category of charInfo is
 * CATEGORY_PLAYER) require non-null field_0x1C with valid frame 0/1 matrices;
 * VacuumEggItem::fn_8005BBEC requires non-null m_model; locked m_effect shared_ptrs are
 * dereferenced without a null check after !m_effect.expired(). */
#include "Game/CharInfo.h"
#include "Game/EffectElement.h"
#include "Game/MetersToUnits.h"
#include "Game/MinMax.h"
#include "Game/PlayerCommands.h"
#include "Game/Target.h"
#include "Game/AudioLoopHandle.h"
#include "Game/AudioManager.h"
#include "Game/WeaponModel.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponVacuumBase.h"
#include "Game/fn_8005E418.h"
#include "Game/ResourceRequest.h"
#include "Game/WeaponSpecialInitialize.h"
#include "Game/fn_8040_vector_types.h"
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
              const UnkWeaponModelDesc_8006465C *desc);
    virtual ~VacuumEgg();
    virtual void Update(float dt);
    virtual void fn_8005CF64();
    virtual void fn_8005CF38();
    virtual bool fn_8005C0DC() {
        return true;
    }
    virtual void StartVacuum();
    virtual void StopVacuum();
    virtual void OnEndVacuumObject(int count);
    virtual void Shoot(const Vector3 *velocity);
    virtual const Matrix34 *GetMuzzleMatrix();
    virtual void SyncAmmo(int count);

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
CHECK_SIZEOF(VacuumEgg, 0x98);

class VacuumEggItem : public Weapon::Item {
  public:
    VacuumEggItem(const UnkWeaponModelDesc_8006465C *desc) : Weapon::Item(desc) {}
    virtual ~VacuumEggItem();
    virtual void fn_8005BBEC(int value);
};
CHECK_SIZEOF(VacuumEggItem, 0x10);

const UnkWeaponModelPart_8006465C s_weaponParts[2] = {
    {-1, 0x2328, 0x54, -1, 0, 0},
    {0x251C, -1, 0x55, -1, 0, 0},
};

const int s_weaponNumbers[2] = {0x2329, 0x251C};

const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 2, s_weaponNumbers, 2};

const UnkWeaponModelPart_8006465C s_itemParts[2] = {
    {-1, 0x801, 0x54, -1, 0, 0},
    {0x251C, -1, 0x55, -1, 0, 0},
};

const int s_itemNumbers[2] = {0x2328, 0x801};

const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 2, s_itemNumbers, 2};

VacuumEgg::VacuumEgg(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id kind,
                     const UnkWeaponModelDesc_8006465C *desc)
    : Weapon::WeaponVacuumBase(owner, kind) {
    field_0x1C = new WeaponModel(m_owner, desc);
    m_scale = 1.0f;
    m_count = 0;
    m_cooldown = 0.0f;
    m_hidden = false;
}

VacuumEgg::~VacuumEgg() {
    if (field_0x1C != 0) {
        delete field_0x1C;
    }
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
    }
    m_soundHandle.Stop();
}

/* Preconditions: whenever field_0x1C is non-null, frame 0 (field_0x1C->GetFrameMatrix(0)) must be
 * valid before any target or character check; on the non-expired target branch, targetWeak must
 * not expire between expired() and lock() because the returned shared_ptr is dereferenced without
 * a null check; and any non-null value locked from WeaponBase::field_0x4 must point to a
 * Weapon::WeaponVacuumBase (static_pointer_cast does not check the type; an empty pointer is
 * passed on as empty). */
void VacuumEgg::Update(float dt) {
    Weapon::WeaponVacuumBase::Update(dt);

    if (field_0x1C != 0) {
        m_muzzlePos = GetTranslation(field_0x1C->GetFrameMatrix(0));
    }

    if (m_cooldown > 0.0f) {
        m_cooldown = Max(m_cooldown - dt, 0.0f);
    }

    if (m_flags.Test(0) && !HasHeldObject() && m_cooldown <= 0.0f) {
        boost::weak_ptr<Target> targetWeak = FindVacuumTarget(s_vacuumRadius);

        if (m_cooldown > 0.0f) {
            m_cooldown = Max(m_cooldown - dt, 0.0f);
        }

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
                        boost::static_pointer_cast<Weapon::WeaponVacuumBase>(field_0x4.lock());
                    int flag = m_flags.Test(2) ? 0 : 1;
                    charInfo->ReceiveCommand(
                        new VacuumCommand(boost::weak_ptr<Target>(target),
                                          boost::weak_ptr<Weapon::WeaponVacuumBase>(self), flag));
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

void VacuumEgg::fn_8005CF64() {
    if (field_0x1C != 0) {
        field_0x1C->fn_80063130();
    }
    m_hidden = false;
}

void VacuumEgg::fn_8005CF38() {
    if (field_0x1C != 0) {
        field_0x1C->fn_80063154();
    }
    m_hidden = true;
}

void VacuumEgg::StartVacuum() {
    Weapon::WeaponVacuumBase::StartVacuum();
    StartEffect();
    m_cooldown = 0.0f;
    m_soundHandle.Stop();
    m_soundHandle = PlayLoopFollowing(0xE02A, &m_muzzlePos, this);
}

void VacuumEgg::StopVacuum() {
    Weapon::WeaponVacuumBase::StopVacuum();
    StopEffect();
    m_soundHandle.Stop();
}

void VacuumEgg::OnEndVacuumObject(int count) {
    Weapon::WeaponVacuumBase::OnEndVacuumObject(count);
    AudioManager::Instance()->Play(0xE02B, &m_muzzlePos, 0, SE_OPTION_POSITION);

    int capacity;
    int itemCount;
    GetCapacity(GetKind(), &capacity, &itemCount);

    m_count += count;
    if (m_count >= capacity) {
        m_count -= capacity;
        boost::shared_ptr<CharInfo> owner = GetOwner().lock();
        if (owner) {
            for (int i = 0; i < itemCount; ++i) {
                owner->ReceiveCommand(new Player::GetItemCommand(ITEM_1UP, 1, true, 4));
            }
            AudioManager::Instance()->Play(0xE02C, &m_muzzlePos, 0, SE_OPTION_POSITION);
            fn_8005E418(field_0x1C->GetFrameMatrix(1), 0xB6, owner);
        }
    }

    UpdateScale();
}

void VacuumEgg::Shoot(const Vector3 *velocity) {
    Weapon::WeaponVacuumBase::Shoot(velocity);
}

const Matrix34 *VacuumEgg::GetMuzzleMatrix() {
    return field_0x1C->GetFrameMatrix(0);
}

void VacuumEgg::SyncAmmo(int count) {
    m_count = CalcFillStep(m_kind, count);
    UpdateScale();
}

void VacuumEgg::UpdateScale() {
    m_scale = 0.08f * m_count + 1.0f;
    Vector3 scale(m_scale, m_scale, m_scale);
    field_0x1C->fn_800631FC(1, &scale);
}

void VacuumEgg::StartEffect() {
    m_effect = fn_8005E468(field_0x1C->GetFrameMatrix(0), 0x13E, m_owner);
    if (m_hidden && !m_effect.expired()) {
        m_effect.lock()->SetFlags(Effect::System::ELEMENT_HIDDEN);
    }
}

void VacuumEgg::StopEffect() {
    if (!m_effect.expired()) {
        m_effect.lock()->SetFlags(Effect::System::ELEMENT_STOP_REQUESTED);
        m_effect.reset();
    }
}

VacuumEggItem::~VacuumEggItem() {}

void VacuumEggItem::fn_8005BBEC(int value) {
    field_0xC = value;
    int step = CalcFillStep(m_kind, value);
    float s = 1.0f + 0.08f * step;
    Vector3 scale(s, s, s);
    m_model->fn_800631FC(1, &scale);
}

} // namespace

namespace WeaponSpecialVacuumEgg {

void Initialize() {
    RequestResourceByIndex(0x54, REQUEST_FILE);
    RequestResourceByIndex(0x55, REQUEST_FILE);
    fn_8005B760(Weapon::Kind::VacuumEgg01);
    fn_8005B760(Weapon::Kind::VacuumEgg02);
}

void Finalize() {}

} // namespace WeaponSpecialVacuumEgg

namespace {

Weapon::WeaponBase *VacuumEgg::Create01(const boost::weak_ptr<CharInfo> &owner) {
    return new VacuumEgg(owner, Weapon::Kind::VacuumEgg01, &s_weaponModel);
}

Weapon::Item *VacuumEgg::CreateItem01() {
    return new VacuumEggItem(&s_itemModel);
}

Weapon::WeaponBase *VacuumEgg::Create02(const boost::weak_ptr<CharInfo> &owner) {
    return new VacuumEgg(owner, Weapon::Kind::VacuumEgg02, &s_weaponModel);
}

Weapon::Item *VacuumEgg::CreateItem02() {
    return new VacuumEggItem(&s_itemModel);
}

const char *VacuumEgg::s_name01 = "VacuumEgg01";
const char *VacuumEgg::s_name02 = "VacuumEgg02";

} // namespace

/* The descriptions of the two weapon kinds (layout in WeaponItem.h). */
UnkWeaponDescription_8005B9D4 g_vacuumEgg01Description = {
    VacuumEgg::s_name01,
    VacuumEgg::Create01,
    VacuumEgg::CreateItem01,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    20,
    3,
    0x2002,
    0.5f,
    1.0f,
    1.0f,
};

UnkWeaponDescription_8005B9D4 g_vacuumEgg02Description = {
    VacuumEgg::s_name02,
    VacuumEgg::Create02,
    VacuumEgg::CreateItem02,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    30,
    3,
    0x2002,
    0.5f,
    1.0f,
    1.0f,
};
