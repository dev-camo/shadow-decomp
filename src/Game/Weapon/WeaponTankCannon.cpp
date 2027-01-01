/* Weapon::TankCannon (class name from RTTI, with Weapon::WeaponCannonBase as its only direct base):
 * a cannon (Kind::TankCannon). File name inferred from the class. The names of the static and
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

class TankCannon : public WeaponCannonBase {
  public:
    TankCannon(const boost::weak_ptr<CharInfo> &owner);
    virtual ~TankCannon();
    virtual bool IsAlwaysAimed();
    /* Starts the model's motion 1 and plays the sound and the effect of a shot at its frame 0. */
    virtual void PlayShotEffects();

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    static const char *s_name;
};
CHECK_SIZEOF_GC(Weapon::TankCannon, 0x3C);
CHECK_SIZEOF_PS2(Weapon::TankCannon, 0x50);

const char *TankCannon::s_name = "TankCannon";

static const WeaponModelMotionDesc s_tankCannonMotions[2] = {
    {-1, 0, 0},
    {WeaponFile::GUNCANNON02_ANM_SHOT_MTN, 0, 0},
};

static const WeaponModelPartDesc s_weaponParts[1] = {
    {-1, 0x2328, WeaponFile::GUNCANNON02_DFF, WeaponFile::GUNCANNON02_BON, s_tankCannonMotions, 2},
};

static const int s_weaponNodeIds[1] = {0x2329};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 1, s_weaponNodeIds, 1};

static const WeaponModelPartDesc s_itemParts[1] = {
    {-1, 0x801, WeaponFile::GUNCANNON02_DFF, -1, 0, 0},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 1, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline TankCannon::TankCannon(const boost::weak_ptr<CharInfo> &owner)
    : WeaponCannonBase(owner, Kind::TankCannon, &s_weaponModel) {}

void TankCannon::PlayShotEffects() {
    m_model->SetMotion(1);
    Matrix34 *matrix = m_model->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(SE_WV23_TANKFIRE, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(m_model->GetFrameMatrix(0), COMMON_EFFECT_GUN_TANK, m_owner);
}

void TankCannon::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::GUNCANNON02_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::GUNCANNON02_BON, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::GUNCANNON02_ANM_SHOT_MTN, REQUEST_FILE);
    Bullet::Initialize(Kind::TankCannon);
    SetAvailable(Kind::TankCannon);
}

void TankCannon::Finalize() {
    printf("%s::Finalize\n", s_name);
    Bullet::Finalize(Kind::TankCannon);
}

WeaponBase *TankCannon::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new TankCannon(owner);
}

Item *TankCannon::CreateItem() {
    return new Item(&s_itemModel);
}

bool TankCannon::IsAlwaysAimed() {
    return true;
}

TankCannon::~TankCannon() {}

} // namespace Weapon

/* The gadget type descriptor for "TankCannon" (name inferred; USA 0x8051F8C8). */
GadgetTypeInfo g_tankCannonGadgetTypeInfo = {
    Weapon::TankCannon::s_name,
    Weapon::TankCannon::Initialize,
    Weapon::TankCannon::Finalize,
    0,
    0,
    0x80,
    0xDE,
    4,
    0,
    0,
    0,
};

Weapon::Description g_tankCannonDescription = {
    Weapon::TankCannon::s_name,
    Weapon::TankCannon::Create,
    Weapon::TankCannon::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    4,
    1,
    SE_WV02_GETWEAPON3,
    0.0f,
    1.0f,
    1.0f,
};
