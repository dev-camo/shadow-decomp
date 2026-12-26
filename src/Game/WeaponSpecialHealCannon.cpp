/* HealCannon (class name from RTTI, with Weapon::WeaponCannonBase as its only direct base): the
 * cannon of the two weapon kinds 0x41 and 0x42, "HealCannon01" and "HealCannon02". The file name
 * and the class's unnamed namespace come from the RTTI name
 * "@unnamed@WeaponSpecialHealCannon_cpp@::HealCannon". The names of the static methods and of
 * the static members are inferred from the code. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first), except fn_8005C0DC, whose in-class
 * definition is emitted before all of them. */
#include "Game/MetersToUnits.h"
#include "Game/AudioManager.h"
#include "Game/WeaponModel.h"
#include "Game/WeaponCannonBase.h"
#include "Game/WeaponItem.h"
#include "Game/ResourceRequest.h"
#include "Game/WeaponSpecialInitialize.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace {

/* The two weapon kinds of the heal cannon, passed to WeaponCannonBase and fn_8005B760. */
const int kHealCannon01Kind = 0x41;
const int kHealCannon02Kind = 0x42;

class HealCannon : public Weapon::WeaponCannonBase {
  public:
    HealCannon(const boost::weak_ptr<CharInfo> &owner, int kind);
    /* Defined out of class although it is empty: the original's destructor is the last function
     * before the start-up function, and an implicit or in-class one is emitted before
     * fn_8005C0DC instead. */
    virtual ~HealCannon();
    /* Returns true where Weapon::WeaponBase's returns false. */
    virtual bool fn_8005C0DC() {
        return true;
    }
    /* Passes sound 0xE02D at the position of the model's frame 0 to AudioManager::Play. */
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
CHECK_SIZEOF(HealCannon, 0x3C);

/* The model descriptions of the weapon and of its item (placeholder names, see
 * WeaponModel.h); both weapon kinds use them. */
const UnkWeaponModelPart_8006465C s_weaponParts[3] = {
    {-1, 0x2328, 0x48, -1, 0, 0},
    {0x2328, -1, 0x4A, -1, 0, 0},
    {0x2328, -1, 0x49, -1, 0, 0},
};

const int s_weaponNumbers[1] = {0x2329};

const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 3, s_weaponNumbers, 1};

const UnkWeaponModelPart_8006465C s_itemParts[3] = {
    {-1, 0x801, 0x48, -1, 0, 0},
    {0x2328, -1, 0x4A, -1, 0, 0},
    {0x2328, -1, 0x49, -1, 0, 0},
};

const int s_itemNumbers[2] = {0x2328, 0x801};

const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 3, s_itemNumbers, 2};

const char *HealCannon::s_name01 = "HealCannon01";
const char *HealCannon::s_name02 = "HealCannon02";

/* inline: the original has no out-of-line constructor; Create01 and Create02 expand it. That the
 * weapon kind is a constructor parameter is inferred from the two factories, which differ only in
 * the kind they pass to WeaponCannonBase. */
inline HealCannon::HealCannon(const boost::weak_ptr<CharInfo> &owner, int kind)
    : Weapon::WeaponCannonBase(owner, kind, &s_weaponModel) {}

HealCannon::~HealCannon() {}

void HealCannon::PlayShotEffects() {
    /* Matching workaround: the frame's matrix is a named local. The original copies the pointer
     * that WeaponModel::GetFrameMatrix returns to r0 before it sets up the GetTranslation call
     * (0x802759F0, USA (GUPE8P)), as MWCC does for a named variable; passing the call's result
     * directly, also through an inline helper, moves it straight to r4 and gives 92 bytes against
     * 96 (measured). Whether the original names the pointer is not known. Revisit when another form
     * with the same code is found. */
    Matrix34 *matrix = field_0x1C->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(0xE02D, &position, 0, SE_OPTION_POSITION);
}

} // namespace

namespace WeaponSpecialHealCannon {

/* Passes the three numbers of the model descriptions' parts (field_0x8 of each part) to
 * RequestResourceByIndex and the two weapon kinds to fn_8005B760. Apart from the name it prints
 * first and its fn_80051CC8 call, Weapon::HeavyShot::Initialize makes the same calls for its
 * numbers and kind; that this is the heal cannon's load hook is inferred from that.
 * WeaponSpecial::Initialize calls it after four other functions. */
void Initialize() {
    RequestResourceByIndex(0x48, REQUEST_FILE);
    RequestResourceByIndex(0x49, REQUEST_FILE);
    RequestResourceByIndex(0x4A, REQUEST_FILE);
    fn_8005B760(kHealCannon01Kind);
    fn_8005B760(kHealCannon02Kind);
}

/* Does nothing. WeaponSpecial::Finalize calls it after four other functions. */
void Finalize() {}

} // namespace WeaponSpecialHealCannon

namespace {

Weapon::WeaponBase *HealCannon::Create01(const boost::weak_ptr<CharInfo> &owner) {
    return new HealCannon(owner, kHealCannon01Kind);
}

Weapon::Item *HealCannon::CreateItem01() {
    return new Weapon::Item(&s_itemModel);
}

Weapon::WeaponBase *HealCannon::Create02(const boost::weak_ptr<CharInfo> &owner) {
    return new HealCannon(owner, kHealCannon02Kind);
}

Weapon::Item *HealCannon::CreateItem02() {
    return new Weapon::Item(&s_itemModel);
}

} // namespace

/* The descriptions of the two weapon kinds (layout in WeaponItem.h). The first words of the records
 * of weapon kinds 0x41 and 0x42 in the weapon table at 0x8051DF38 (the words at 0x8051E348 and
 * 0x8051E358, USA (GUPE8P)) point to them. They differ in the name, the two creators and
 * field_0x18. */
UnkWeaponDescription_8005B9D4 lbl_8054D200 = {
    HealCannon::s_name01,
    HealCannon::Create01,
    HealCannon::CreateItem01,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    0xA,
    2,
    0x2002,
    1.0f,
    1.0f,
    1.0f,
};

UnkWeaponDescription_8005B9D4 lbl_8054D230 = {
    HealCannon::s_name02,
    HealCannon::Create02,
    HealCannon::CreateItem02,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    0x14,
    2,
    0x2002,
    1.0f,
    1.0f,
    1.0f,
};
