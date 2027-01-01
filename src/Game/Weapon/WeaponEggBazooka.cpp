/* Weapon::EggBazooka (class name from RTTI, with Weapon::WeaponCannonBase as its only direct base):
 * a cannon (Kind::EggBazooka). File name inferred from the class. The names of the static and
 * non-virtual methods are inferred from the code. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Weapon/WeaponFile.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/WeaponCannonBase.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Weapon/WeaponItem.h"
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

class EggBazooka : public WeaponCannonBase {
  public:
    EggBazooka(const boost::weak_ptr<CharInfo> &owner);
    virtual ~EggBazooka();
    /* Starts the model's motion 1 and plays the sound and the effects of a shot at its frames. */
    virtual void PlayShotEffects();

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    static const char *s_name;
};
CHECK_SIZEOF_GC(Weapon::EggBazooka, 0x3C);
CHECK_SIZEOF_PS2(Weapon::EggBazooka, 0x50);

const char *EggBazooka::s_name = "EggBazooka";

static const WeaponModelPartDesc s_weaponParts[2] = {
    {-1, 0x2328, WeaponFile::EGGCANNON01_DFF, -1, 0, 0},
    {0x233C, -1, WeaponFile::EGGCANNON01LIGHT_DFF, -1, 0, 0},
};

static const int s_weaponNodeIds[2] = {0x2329, 0x2332};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 2, s_weaponNodeIds, 2};

static const WeaponModelPartDesc s_itemParts[2] = {
    {-1, 0x801, WeaponFile::EGGCANNON01_DFF, -1, 0, 0},
    {0x233C, -1, WeaponFile::EGGCANNON01LIGHT_DFF, -1, 0, 0},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 2, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline EggBazooka::EggBazooka(const boost::weak_ptr<CharInfo> &owner)
    : WeaponCannonBase(owner, Kind::EggBazooka, &s_weaponModel) {}

void EggBazooka::PlayShotEffects() {
    m_model->SetMotion(1);

    Matrix34 *matrix = m_model->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(SE_WV21_BAZOOKA, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(m_model->GetFrameMatrix(0), COMMON_EFFECT_GUN_BAZOOKA, m_owner);
    PlayEffect(m_model->GetFrameMatrix(1), COMMON_EFFECT_GUN_BAZOOKA_E, m_owner);
}

void EggBazooka::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::EGGCANNON01_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::EGGCANNON01LIGHT_DFF, REQUEST_FILE);
    Bullet::Initialize(Kind::EggBazooka);
    SetAvailable(Kind::EggBazooka);
}

void EggBazooka::Finalize() {
    printf("%s::Finalize\n", s_name);
    Bullet::Finalize(Kind::EggBazooka);
}

WeaponBase *EggBazooka::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new EggBazooka(owner);
}

Item *EggBazooka::CreateItem() {
    return new Item(&s_itemModel);
}

EggBazooka::~EggBazooka() {}

} // namespace Weapon

GadgetTypeInfo g_eggBazookaGadgetTypeInfo = {
    Weapon::EggBazooka::s_name,
    Weapon::EggBazooka::Initialize,
    Weapon::EggBazooka::Finalize,
    0,
    0,
    0x80,
    0xE1,
    4,
    0,
    0,
    0,
};

Weapon::Description g_eggBazookaDescription = {
    Weapon::EggBazooka::s_name,
    Weapon::EggBazooka::Create,
    Weapon::EggBazooka::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    6,
    1,
    SE_WV04_GETWEAPON5,
    1.0f,
    1.0f,
    1.0f,
};
