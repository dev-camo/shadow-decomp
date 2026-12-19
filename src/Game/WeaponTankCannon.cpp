/* Weapon::TankCannon (class name from RTTI, with Weapon::WeaponCannonBase as its only direct base):
 * a cannon weapon of type 0xE. File name inferred from the class. The names of the static and
 * non-virtual methods are inferred from the code. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/GadgetTypeInfo.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWeaponModel_800631FC.h"
#include "Game/WeaponCannonBase.h"
#include "Game/WeaponItem.h"
#include "Game/fn_8005E418.h"
#include "Game/fn_8006_resource_list.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

/* The weapon type and bullet kind of the TankCannon. */
static const int kTankCannonType = 0xE;
static const int kTankCannonBulletKind = 0xE;

class TankCannon : public WeaponCannonBase {
  public:
    TankCannon(const boost::weak_ptr<CharInfo> &owner);
    virtual ~TankCannon();
    /* Overrides WeaponBase::fn_8005C0DC (which returns false) to return true. */
    virtual bool fn_8005C0DC();
    /* Triggers model action 1 via fn_80063258, plays sound 0x2017 at frame 0 (requiring a live
     * sound manager from UnkSoundManagerSingleton_80053164::Instance()), and spawns effect 0x115 at
     * frame 0 through fn_8005E418. Requires a live field_0x1C model with usable frame-0 storage
     * (fn_80063234(field_0x1C, 0) is dereferenced by fn_8040FB08). When m_owner is live,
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
CHECK_SIZEOF(Weapon::TankCannon, 0x3C);

const char *TankCannon::s_name = "TankCannon";

static const UnkWeaponModelSubPart_80063828 s_tankCannonSubParts[2] = {
    {-1, 0, 0},
    {0x73, 0, 0},
};

static const UnkWeaponModelPart_8006465C s_weaponParts[1] = {
    {-1, 0x2328, 0x38, 0x62, s_tankCannonSubParts, 2},
};

static const int s_weaponNumbers[1] = {0x2329};

static const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 1, s_weaponNumbers, 1};

static const UnkWeaponModelPart_8006465C s_itemParts[1] = {
    {-1, 0x801, 0x38, -1, 0, 0},
};

static const int s_itemNumbers[2] = {0x2328, 0x801};

static const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 1, s_itemNumbers, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline TankCannon::TankCannon(const boost::weak_ptr<CharInfo> &owner)
    : WeaponCannonBase(owner, kTankCannonType, &s_weaponModel) {}

void TankCannon::PlayShotEffects() {
    fn_80063258(field_0x1C, 1);
    /* Matching workaround: the frame's matrix is a named local so MWCC copies fn_80063234's
     * return value through r0 before setting up fn_8040FB08. Revisit when another form with the
     * same code is found. */
    Fn8040Matrix34 *matrix = fn_80063234(field_0x1C, 0);
    Fn8040Vector3 position = fn_8040FB08(matrix);

    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x2017, &position, 0, 1, 0, 0);
    fn_8005E418(fn_80063234(field_0x1C, 0), 0x115, m_owner);
}

void TankCannon::Initialize() {
    printf("%s::Initialize\n", s_name);
    fn_8006B50C(0x38, 0);
    fn_8006B50C(0x62, 0);
    fn_8006B50C(0x73, 0);
    fn_80051CC8(kTankCannonBulletKind);
    fn_8005B760(kTankCannonType);
}

void TankCannon::Finalize() {
    printf("%s::Finalize\n", s_name);
    fn_80051C80(kTankCannonBulletKind);
}

WeaponBase *TankCannon::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new TankCannon(owner);
}

Item *TankCannon::CreateItem() {
    return new Item(&s_itemModel);
}

bool TankCannon::fn_8005C0DC() {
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

/* The weapon description record for "TankCannon" (name inferred; USA 0x8051F8EC).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * storing 1.0f and 5.0f in __sinit. Revisit when the original initializer is found. */
UnkWeaponDescription_8005B9D4 g_tankCannonDescription = {
    Weapon::TankCannon::s_name,
    Weapon::TankCannon::Create,
    Weapon::TankCannon::CreateItem,
    0,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    4,
    1,
    0x2002,
    0.0f,
    1.0f,
    1.0f,
};
