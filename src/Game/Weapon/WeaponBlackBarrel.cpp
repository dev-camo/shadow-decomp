/* Weapon::BlackBarrel (class name from RTTI, with Weapon::WeaponCannonBase as its only direct
 * base): a cannon (Kind::BlackBarrel). File name inferred from the class. The names of the static
 * and non-virtual methods are inferred from the code. Definitions are in reverse address order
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

class BlackBarrel : public WeaponCannonBase {
  public:
    BlackBarrel(const boost::weak_ptr<CharInfo> &owner);
    virtual ~BlackBarrel();
    /* Plays the sound and the effect of a shot at the model's frame 0. */
    virtual void PlayShotEffects();

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    static const char *s_name;
};
CHECK_SIZEOF_GC(Weapon::BlackBarrel, 0x3C);
CHECK_SIZEOF_PS2(Weapon::BlackBarrel, 0x50);

const char *BlackBarrel::s_name = "BlackBarrel";

static const WeaponModelMotionDesc s_barrelMotions[1] = {
    {WeaponFile::BKCANNON00PUMP_ANM_MTN, 0, 0},
};

static const WeaponModelPartDesc s_weaponParts[4] = {
    {-1, 0x2328, WeaponFile::BKCANNON00_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::BKCANNON00PUMP_DFF, WeaponFile::BKCANNON00PUMP_BON, s_barrelMotions,
     1},
    {0x251C, -1, WeaponFile::BKCANNON00LIGHT_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::BKCANNON00MUZZLE_DFF, -1, 0, 0},
};

static const int s_weaponNodeIds[2] = {0x2329, 0x2329};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 4, s_weaponNodeIds, 2};

static const WeaponModelPartDesc s_itemParts[4] = {
    {-1, 0x801, WeaponFile::BKCANNON00_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::BKCANNON00PUMP_DFF, WeaponFile::BKCANNON00PUMP_BON, s_barrelMotions,
     1},
    {0x251C, -1, WeaponFile::BKCANNON00LIGHT_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::BKCANNON00MUZZLE_DFF, -1, 0, 0},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 4, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline BlackBarrel::BlackBarrel(const boost::weak_ptr<CharInfo> &owner)
    : WeaponCannonBase(owner, Kind::BlackBarrel, &s_weaponModel) {}

void BlackBarrel::PlayShotEffects() {
    Matrix34 *matrix = m_model->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(SE_WV25_BLKBARREL, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(m_model->GetFrameMatrix(0), COMMON_EFFECT_BK_SHOT_CANNON, m_owner);
}

void BlackBarrel::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::BKCANNON00PUMP_BON, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKCANNON00PUMP_ANM_MTN, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKCANNON00_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKCANNON00PUMP_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKCANNON00LIGHT_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKCANNON00MUZZLE_DFF, REQUEST_FILE);
    Bullet::Initialize(Kind::BlackBarrel);
    SetAvailable(Kind::BlackBarrel);
}

void BlackBarrel::Finalize() {
    printf("%s::Finalize\n", s_name);
    Bullet::Finalize(Kind::BlackBarrel);
}

WeaponBase *BlackBarrel::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new BlackBarrel(owner);
}

Item *BlackBarrel::CreateItem() {
    return new Item(&s_itemModel);
}

BlackBarrel::~BlackBarrel() {}

} // namespace Weapon

/* The gadget type descriptor for "BlackBarrel" (name inferred; USA 0x8051E7C0). */
GadgetTypeInfo g_blackBarrelGadgetTypeInfo = {
    Weapon::BlackBarrel::s_name,
    Weapon::BlackBarrel::Initialize,
    Weapon::BlackBarrel::Finalize,
    0,
    0,
    0x80,
    0xDF,
    4,
    0,
    0,
    0,
};

Weapon::Description g_blackBarrelDescription = {
    Weapon::BlackBarrel::s_name,
    Weapon::BlackBarrel::Create,
    Weapon::BlackBarrel::CreateItem,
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
