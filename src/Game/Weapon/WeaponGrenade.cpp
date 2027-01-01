/* Weapon::Grenade (class name from RTTI, with Weapon::WeaponCannonBase as its only direct base): a
 * cannon (Kind::Grenade). File name inferred from the class. The names of the static and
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

class Grenade : public WeaponCannonBase {
  public:
    Grenade(const boost::weak_ptr<CharInfo> &owner);
    virtual ~Grenade();
    /* Plays the sound and the effect of a shot at the model's frame 0. */
    virtual void PlayShotEffects();

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    static const char *s_name;
};
CHECK_SIZEOF_GC(Weapon::Grenade, 0x3C);
CHECK_SIZEOF_PS2(Weapon::Grenade, 0x50);

const char *Grenade::s_name = "Grenade";

static const WeaponModelPartDesc s_weaponParts[1] = {
    {-1, 0x2328, WeaponFile::GUNCANNON00_DFF, -1, 0, 0},
};

static const int s_weaponNodeIds[1] = {0x2329};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 1, s_weaponNodeIds, 1};

static const WeaponModelPartDesc s_itemParts[1] = {
    {-1, 0x801, WeaponFile::GUNCANNON00_DFF, -1, 0, 0},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 1, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline Grenade::Grenade(const boost::weak_ptr<CharInfo> &owner)
    : WeaponCannonBase(owner, Kind::Grenade, &s_weaponModel) {}

void Grenade::PlayShotEffects() {
    Matrix34 *matrix = m_model->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(SE_WV19_GRENADE, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(m_model->GetFrameMatrix(0), COMMON_EFFECT_GUN_GRENADE, m_owner);
}

void Grenade::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::GUNCANNON00_DFF, REQUEST_FILE);
    Bullet::Initialize(Kind::Grenade);
    SetAvailable(Kind::Grenade);
}

void Grenade::Finalize() {
    printf("%s::Finalize\n", s_name);
    Bullet::Finalize(Kind::Grenade);
}

WeaponBase *Grenade::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new Grenade(owner);
}

Item *Grenade::CreateItem() {
    return new Item(&s_itemModel);
}

Grenade::~Grenade() {}

} // namespace Weapon

/* The gadget type descriptor for "Grenade" (name inferred; USA 0x8051EA68). */
GadgetTypeInfo g_grenadeGadgetTypeInfo = {
    Weapon::Grenade::s_name,
    Weapon::Grenade::Initialize,
    Weapon::Grenade::Finalize,
    0,
    0,
    0x80,
    0xDC,
    4,
    0,
    0,
    0,
};

Weapon::Description g_grenadeDescription = {
    Weapon::Grenade::s_name,
    Weapon::Grenade::Create,
    Weapon::Grenade::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    6,
    1,
    SE_WV02_GETWEAPON3,
    0.0f,
    1.0f,
    1.0f,
};
