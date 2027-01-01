/* Weapon::BigBarrel (class name from RTTI, with Weapon::WeaponCannonBase as its only direct base):
 * a cannon (Kind::BigBarrel). File name inferred from the class. The names of the static and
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

class BigBarrel : public WeaponCannonBase {
  public:
    BigBarrel(const boost::weak_ptr<CharInfo> &owner);
    virtual ~BigBarrel();
    virtual bool IsAlwaysAimed();
    /* Plays the sound and the effect of a shot at the model's frame 0. */
    virtual void PlayShotEffects();

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    static const char *s_name;
};
CHECK_SIZEOF_GC(Weapon::BigBarrel, 0x3C);
CHECK_SIZEOF_PS2(Weapon::BigBarrel, 0x50);

const char *BigBarrel::s_name = "BigBarrel";

static const WeaponModelMotionDesc s_barrelMotions[1] = {
    {WeaponFile::BKCANNON01PUMP_ANM_PUMP_MTN, 0, 0},
};

static const WeaponModelPartDesc s_weaponParts[4] = {
    {-1, 0x2328, WeaponFile::BKCANNON01_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::BKCANNON01PUMP_DFF, WeaponFile::BKCANNON01PUMP_BON, s_barrelMotions,
     1},
    {0x251C, -1, WeaponFile::BKCANNON01LIGHT_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::BKCANNON01PARTS_DFF, -1, 0, 0},
};

static const int s_weaponNodeIds[2] = {0x2329, 0x2329};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 4, s_weaponNodeIds, 2};

static const WeaponModelPartDesc s_itemParts[4] = {
    {-1, 0x801, WeaponFile::BKCANNON01_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::BKCANNON01PUMP_DFF, WeaponFile::BKCANNON01PUMP_BON, s_barrelMotions,
     1},
    {0x251C, -1, WeaponFile::BKCANNON01LIGHT_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::BKCANNON01PARTS_DFF, -1, 0, 0},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 4, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline BigBarrel::BigBarrel(const boost::weak_ptr<CharInfo> &owner)
    : WeaponCannonBase(owner, Kind::BigBarrel, &s_weaponModel) {}

void BigBarrel::PlayShotEffects() {
    Matrix34 *matrix = m_model->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(SE_WV27_BIGBARREL, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(m_model->GetFrameMatrix(0), COMMON_EFFECT_BK_SHOT_CANNON, m_owner);
}

void BigBarrel::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::BKCANNON01PUMP_BON, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKCANNON01PUMP_ANM_PUMP_MTN, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKCANNON01_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKCANNON01PUMP_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKCANNON01LIGHT_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKCANNON01PARTS_DFF, REQUEST_FILE);
    Bullet::Initialize(Kind::BigBarrel);
    SetAvailable(Kind::BigBarrel);
}

void BigBarrel::Finalize() {
    printf("%s::Finalize\n", s_name);
    Bullet::Finalize(Kind::BigBarrel);
}

WeaponBase *BigBarrel::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new BigBarrel(owner);
}

Item *BigBarrel::CreateItem() {
    return new Item(&s_itemModel);
}

bool BigBarrel::IsAlwaysAimed() {
    return true;
}

BigBarrel::~BigBarrel() {}

} // namespace Weapon

/* The gadget type descriptor for "BigBarrel" (name inferred; USA 0x8051E710). */
GadgetTypeInfo g_bigBarrelGadgetTypeInfo = {
    Weapon::BigBarrel::s_name,
    Weapon::BigBarrel::Initialize,
    Weapon::BigBarrel::Finalize,
    0,
    0,
    0x80,
    0xE0,
    4,
    0,
    0,
    0,
};

Weapon::Description g_bigBarrelDescription = {
    Weapon::BigBarrel::s_name,
    Weapon::BigBarrel::Create,
    Weapon::BigBarrel::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    8,
    1,
    SE_WV03_GETWEAPON4,
    1.0f,
    1.0f,
    1.0f,
};
