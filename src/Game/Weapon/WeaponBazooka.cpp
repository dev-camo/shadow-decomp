/* Weapon::Bazooka (class name from RTTI, with Weapon::WeaponCannonBase as its only direct base): a
 * cannon (Kind::Bazooka). File name inferred from the class. The names of the static and
 * non-virtual methods are inferred from the code. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Weapon/WeaponFile.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/WeaponCannonBase.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Weapon/WeaponItem.h"
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Sound/SoundId.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

class Bazooka : public WeaponCannonBase {
  public:
    Bazooka(const boost::weak_ptr<CharInfo> &owner);
    virtual ~Bazooka();
    virtual bool IsAlwaysAimed();
    /* Starts the model's motion 1 and plays the sound and the effects of a shot at its frames. */
    virtual void PlayShotEffects();

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    static const char *s_name;
};
CHECK_SIZEOF_GC(Weapon::Bazooka, 0x3C);
CHECK_SIZEOF_PS2(Weapon::Bazooka, 0x50);

const char *Bazooka::s_name = "Bazooka";

static const WeaponModelPartDesc s_weaponParts[2] = {
    {-1, 0x2328, WeaponFile::GUNCANNON01_DFF, -1, 0, 0},
    {0x233C, -1, WeaponFile::GUNCANNON01SCOPE_DFF, -1, 0, 0},
};

static const int s_weaponNodeIds[2] = {0x2329, 0x2332};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 2, s_weaponNodeIds, 2};

static const WeaponModelPartDesc s_itemParts[2] = {
    {-1, 0x801, WeaponFile::GUNCANNON01_DFF, -1, 0, 0},
    {0x233C, -1, WeaponFile::GUNCANNON01SCOPE_DFF, -1, 0, 0},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 2, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline Bazooka::Bazooka(const boost::weak_ptr<CharInfo> &owner)
    : WeaponCannonBase(owner, Kind::Bazooka, &s_weaponModel) {}

void Bazooka::PlayShotEffects() {
    m_model->SetMotion(1);
    Matrix34 *matrix = m_model->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(SE_WV21_BAZOOKA, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(m_model->GetFrameMatrix(0), COMMON_EFFECT_GUN_BAZOOKA, m_owner);
    PlayEffect(m_model->GetFrameMatrix(1), COMMON_EFFECT_GUN_BAZOOKA_E, m_owner);
}

void Bazooka::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::GUNCANNON01_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::GUNCANNON01SCOPE_DFF, REQUEST_FILE);
    Bullet::Initialize(Kind::Bazooka);
    SetAvailable(Kind::Bazooka);
}

void Bazooka::Finalize() {
    printf("%s::Finalize\n", s_name);
    Bullet::Finalize(Kind::Bazooka);
}

WeaponBase *Bazooka::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new Bazooka(owner);
}

Item *Bazooka::CreateItem() {
    return new Item(&s_itemModel);
}

bool Bazooka::IsAlwaysAimed() {
    return true;
}

Bazooka::~Bazooka() {}

} // namespace Weapon

/* The gadget type descriptor for "Bazooka" (name inferred; USA 0x8051E660). */
GadgetTypeInfo g_bazookaGadgetTypeInfo = {
    Weapon::Bazooka::s_name,
    Weapon::Bazooka::Initialize,
    Weapon::Bazooka::Finalize,
    0,
    0,
    0x80,
    0xDD,
    4,
    0,
    0,
    0,
};

Weapon::Description g_bazookaDescription = {
    Weapon::Bazooka::s_name,
    Weapon::Bazooka::Create,
    Weapon::Bazooka::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    6,
    1,
    SE_WV02_GETWEAPON3,
    1.0f,
    1.0f,
    1.0f,
};
