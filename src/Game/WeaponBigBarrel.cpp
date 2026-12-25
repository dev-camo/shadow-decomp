/* Weapon::BigBarrel (class name from RTTI, with Weapon::WeaponCannonBase as its only direct base):
 * a cannon weapon of kind 0x10. File name inferred from the class. The names of the static and
 * non-virtual methods are inferred from the code. Definitions are in reverse address order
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

/* The weapon kind and bullet kind of the BigBarrel. */
static const int kBigBarrelKind = 0x10;
static const int kBigBarrelBulletKind = 0x10;

class BigBarrel : public WeaponCannonBase {
  public:
    BigBarrel(const boost::weak_ptr<CharInfo> &owner);
    virtual ~BigBarrel();
    /* Overrides WeaponBase::fn_8005C0DC (which returns false) to return true. */
    virtual bool fn_8005C0DC();
    /* Plays sound 0x201B at frame 0 (requiring a live sound manager from
     * AudioManager::Instance()) and spawns effect 0x129 at frame 0 through
     * fn_8005E418. Requires a live field_0x1C model with usable frame-0 storage
     * (field_0x1C->GetFrameMatrix(0) is dereferenced by fn_8040FB08). When m_owner is live,
     * fn_8005E418 derives the effect's time-scale float pointer from offset 0x4 of the object at
     * CharInfo::field_0x60 and releases the owner lock before returning; that float storage must
     * remain valid while the effect is updated (an expired owner falls back to global storage). */
    virtual void PlayShotEffects();

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    static const char *s_name;
};
CHECK_SIZEOF(Weapon::BigBarrel, 0x3C);

const char *BigBarrel::s_name = "BigBarrel";

static const UnkWeaponModelSubPart_80063828 s_barrelSubParts[1] = {
    {0x67, 0, 0},
};

static const UnkWeaponModelPart_8006465C s_weaponParts[4] = {
    {-1, 0x2328, 0x7, -1, 0, 0},
    {0x251C, -1, 0xA, 0x58, s_barrelSubParts, 1},
    {0x251C, -1, 0x8, -1, 0, 0},
    {0x251C, -1, 0x9, -1, 0, 0},
};

static const int s_weaponNumbers[2] = {0x2329, 0x2329};

static const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 4, s_weaponNumbers, 2};

static const UnkWeaponModelPart_8006465C s_itemParts[4] = {
    {-1, 0x801, 0x7, -1, 0, 0},
    {0x251C, -1, 0xA, 0x58, s_barrelSubParts, 1},
    {0x251C, -1, 0x8, -1, 0, 0},
    {0x251C, -1, 0x9, -1, 0, 0},
};

static const int s_itemNumbers[2] = {0x2328, 0x801};

static const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 4, s_itemNumbers, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline BigBarrel::BigBarrel(const boost::weak_ptr<CharInfo> &owner)
    : WeaponCannonBase(owner, kBigBarrelKind, &s_weaponModel) {}

void BigBarrel::PlayShotEffects() {
    /* Matching workaround: the frame's matrix is a named local so MWCC copies
     * WeaponModel::GetFrameMatrix's return value through r0 before setting up fn_8040FB08. Revisit
     * when another form with the same code is found. */
    Matrix34 *matrix = field_0x1C->GetFrameMatrix(0);
    Vector3 position = fn_8040FB08(matrix);

    AudioManager::Instance()->Play(0x201B, &position, 0, SE_OPTION_POSITION, 0, 0);
    fn_8005E418(field_0x1C->GetFrameMatrix(0), 0x129, m_owner);
}

void BigBarrel::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(0x58, REQUEST_FILE);
    RequestResourceByIndex(0x67, REQUEST_FILE);
    RequestResourceByIndex(0x7, REQUEST_FILE);
    RequestResourceByIndex(0xA, REQUEST_FILE);
    RequestResourceByIndex(0x8, REQUEST_FILE);
    RequestResourceByIndex(0x9, REQUEST_FILE);
    fn_80051CC8(kBigBarrelBulletKind);
    fn_8005B760(kBigBarrelKind);
}

void BigBarrel::Finalize() {
    printf("%s::Finalize\n", s_name);
    fn_80051C80(kBigBarrelBulletKind);
}

WeaponBase *BigBarrel::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new BigBarrel(owner);
}

Item *BigBarrel::CreateItem() {
    return new Item(&s_itemModel);
}

bool BigBarrel::fn_8005C0DC() {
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

/* The weapon description record for "BigBarrel" (name inferred; USA 0x8051E734). */
UnkWeaponDescription_8005B9D4 g_bigBarrelDescription = {
    Weapon::BigBarrel::s_name,
    Weapon::BigBarrel::Create,
    Weapon::BigBarrel::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    8,
    1,
    0x2003,
    1.0f,
    1.0f,
    1.0f,
};
