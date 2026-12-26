/* Weapon::EggBazooka (class name from RTTI, with Weapon::WeaponCannonBase as its only direct
 * base): a cannon weapon of kind 0x11. File name inferred from the class. The names of the static
 * and non-virtual methods are inferred from the code. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/AudioManager.h"
#include "Game/WeaponModel.h"
#include "Game/WeaponCannonBase.h"
#include "Game/WeaponItem.h"
#include "Game/fn_8005E418.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

/* The weapon kind and bullet kind of the EggBazooka. */
static const int kEggBazookaKind = 0x11;
static const int kEggBazookaBulletKind = 0x11;

class EggBazooka : public WeaponCannonBase {
  public:
    EggBazooka(const boost::weak_ptr<CharInfo> &owner);
    virtual ~EggBazooka();
    /* Triggers field_0x1C->fn_80063258(1), plays sound 0x2015 at frame 0, and spawns effects 0xF7
     * at frame 0 and 0xFD at frame 1. Requires a live field_0x1C model with usable frame storage:
     * field_0x1C->GetFrameMatrix(0) is dereferenced by GetTranslation, and frame 1 falls back to
     * frame 0 in WeaponModel::GetFrameMatrix when absent. */
    virtual void PlayShotEffects();

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    static const char *s_name;
};
CHECK_SIZEOF(Weapon::EggBazooka, 0x3C);

const char *EggBazooka::s_name = "EggBazooka";

static const UnkWeaponModelPart_8006465C s_weaponParts[2] = {
    {-1, 0x2328, 0x30, -1, 0, 0},
    {0x233C, -1, 0x31, -1, 0, 0},
};

static const int s_weaponNumbers[2] = {0x2329, 0x2332};

static const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 2, s_weaponNumbers, 2};

static const UnkWeaponModelPart_8006465C s_itemParts[2] = {
    {-1, 0x801, 0x30, -1, 0, 0},
    {0x233C, -1, 0x31, -1, 0, 0},
};

static const int s_itemNumbers[2] = {0x2328, 0x801};

static const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 2, s_itemNumbers, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline EggBazooka::EggBazooka(const boost::weak_ptr<CharInfo> &owner)
    : WeaponCannonBase(owner, kEggBazookaKind, &s_weaponModel) {}

void EggBazooka::PlayShotEffects() {
    field_0x1C->fn_80063258(1);

    /* Matching workaround: the frame's matrix is a named local so MWCC copies
     * WeaponModel::GetFrameMatrix's return value through r0 before setting up GetTranslation.
     * Revisit when another form with the same code is found. */
    Matrix34 *matrix = field_0x1C->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(0x2015, &position, 0, SE_OPTION_POSITION, 0, 0);
    fn_8005E418(field_0x1C->GetFrameMatrix(0), 0xF7, m_owner);
    fn_8005E418(field_0x1C->GetFrameMatrix(1), 0xFD, m_owner);
}

void EggBazooka::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(0x30, REQUEST_FILE);
    RequestResourceByIndex(0x31, REQUEST_FILE);
    fn_80051CC8(kEggBazookaBulletKind);
    fn_8005B760(kEggBazookaKind);
}

void EggBazooka::Finalize() {
    printf("%s::Finalize\n", s_name);
    fn_80051C80(kEggBazookaBulletKind);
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

/* The weapon kind description (layout in WeaponItem.h). */
UnkWeaponDescription_8005B9D4 g_eggBazookaDescription = {
    Weapon::EggBazooka::s_name,
    Weapon::EggBazooka::Create,
    Weapon::EggBazooka::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    6,
    1,
    0x2004,
    1.0f,
    1.0f,
    1.0f,
};
