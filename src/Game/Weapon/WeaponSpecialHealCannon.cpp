/* HealCannon (class name from RTTI, with Weapon::WeaponCannonBase as its only direct base): the
 * cannon of the two weapon kinds HealCannon01 and HealCannon02. The file name and the class's
 * unnamed namespace come from the RTTI name "@unnamed@WeaponSpecialHealCannon_cpp@::HealCannon".
 * The names of the static methods and of the static members are inferred from the code. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first), except
 * IsAlwaysAimed, whose in-class definition is emitted before all of them. */
#include "Game/Math/MetersToUnits.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Weapon/WeaponFile.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/WeaponCannonBase.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Weapon/WeaponItem.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Weapon/WeaponSpecial.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace {

class HealCannon : public Weapon::WeaponCannonBase {
  public:
    HealCannon(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id kind);
    /* Defined out of class although it is empty: the original's destructor is the last function
     * before the start-up function, and an implicit or in-class one is emitted before IsAlwaysAimed
     * instead. */
    virtual ~HealCannon();
    /* Returns true where Weapon::WeaponBase's returns false. */
    virtual bool IsAlwaysAimed() {
        return true;
    }
    /* Passes SE_SY45_HEALCANNON1 at the position of the model's frame 0 to AudioManager::Play. */
    virtual void PlayShotEffects();

    /* The functions of the two weapon kinds' descriptions. */
    static Weapon::WeaponBase *Create01(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItem01();
    static Weapon::WeaponBase *Create02(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItem02();

    /* The names of the two weapon kinds; the start-up function copies them into the
     * descriptions. */
    static const char *s_name01;
    static const char *s_name02;
};
CHECK_SIZEOF_GC(HealCannon, 0x3C);
CHECK_SIZEOF_PS2(HealCannon, 0x50);

/* The model descriptions of the weapon and of its item; both weapon kinds use them. */
const WeaponModelPartDesc s_weaponParts[3] = {
    {-1, 0x2328, WeaponFile::SPCLHEALGUN_DFF, -1, 0, 0},
    {0x2328, -1, WeaponFile::SPCLHEALGUN_UNIT_DFF, -1, 0, 0},
    {0x2328, -1, WeaponFile::SPCLHEALGUN_GLASS_DFF, -1, 0, 0},
};

const int s_weaponNodeIds[1] = {0x2329};

const WeaponModelDesc s_weaponModel = {s_weaponParts, 3, s_weaponNodeIds, 1};

const WeaponModelPartDesc s_itemParts[3] = {
    {-1, 0x801, WeaponFile::SPCLHEALGUN_DFF, -1, 0, 0},
    {0x2328, -1, WeaponFile::SPCLHEALGUN_UNIT_DFF, -1, 0, 0},
    {0x2328, -1, WeaponFile::SPCLHEALGUN_GLASS_DFF, -1, 0, 0},
};

const int s_itemNodeIds[2] = {0x2328, 0x801};

const WeaponModelDesc s_itemModel = {s_itemParts, 3, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create01 and Create02 expand it. That the
 * weapon kind is a constructor parameter is inferred from the two factories, which differ only in
 * the kind they pass to WeaponCannonBase. */
inline HealCannon::HealCannon(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id kind)
    : Weapon::WeaponCannonBase(owner, kind, &s_weaponModel) {}

HealCannon::~HealCannon() {}

void HealCannon::PlayShotEffects() {
    Matrix34 *matrix = m_model->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(SE_SY45_HEALCANNON1, &position, 0, SE_OPTION_POSITION);
}

} // namespace

namespace WeaponSpecialHealCannon {

/* Requests the three files that the model descriptions name and makes both kinds available. That
 * this is the heal cannon's load hook is inferred from Weapon::HeavyShot::Initialize, which also
 * makes these calls. WeaponSpecial::Initialize calls it. */
void Initialize() {
    RequestResourceByIndex(WeaponFile::SPCLHEALGUN_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::SPCLHEALGUN_GLASS_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::SPCLHEALGUN_UNIT_DFF, REQUEST_FILE);
    Weapon::SetAvailable(Weapon::Kind::HealCannon01);
    Weapon::SetAvailable(Weapon::Kind::HealCannon02);
}

/* Does nothing. WeaponSpecial::Finalize calls it. */
void Finalize() {}

} // namespace WeaponSpecialHealCannon

namespace {

const char *HealCannon::s_name01 = "HealCannon01";

Weapon::WeaponBase *HealCannon::Create01(const boost::weak_ptr<CharInfo> &owner) {
    return new HealCannon(owner, Weapon::Kind::HealCannon01);
}

Weapon::Item *HealCannon::CreateItem01() {
    return new Weapon::Item(&s_itemModel);
}

} // namespace

/* The two descriptions differ in the name, the functions and the ammunition. */
Weapon::Description g_healCannon01Description = {
    HealCannon::s_name01,
    HealCannon::Create01,
    HealCannon::CreateItem01,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    10,
    2,
    SE_WV02_GETWEAPON3,
    1.0f,
    1.0f,
    1.0f,
};

namespace {

const char *HealCannon::s_name02 = "HealCannon02";

Weapon::WeaponBase *HealCannon::Create02(const boost::weak_ptr<CharInfo> &owner) {
    return new HealCannon(owner, Weapon::Kind::HealCannon02);
}

Weapon::Item *HealCannon::CreateItem02() {
    return new Weapon::Item(&s_itemModel);
}

} // namespace

Weapon::Description g_healCannon02Description = {
    HealCannon::s_name02,
    HealCannon::Create02,
    HealCannon::CreateItem02,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    20,
    2,
    SE_WV02_GETWEAPON3,
    1.0f,
    1.0f,
    1.0f,
};
