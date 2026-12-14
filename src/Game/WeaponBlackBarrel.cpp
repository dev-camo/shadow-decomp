/* Weapon::BlackBarrel (class name from RTTI, with Weapon::WeaponCannonBase as its only direct
 * base): a cannon weapon of type 0xF. File name inferred from the class. The names of the static
 * and non-virtual methods are inferred from the code. Definitions are in reverse address order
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

/* The weapon type and bullet kind of the BlackBarrel. */
static const int kBlackBarrelType = 0xF;
static const int kBlackBarrelBulletKind = 0xF;

class BlackBarrel : public WeaponCannonBase {
  public:
    BlackBarrel(const boost::weak_ptr<CharInfo> &owner);
    virtual ~BlackBarrel();
    /* Plays sound 0x2019 at frame 0 (requiring a live sound manager from
     * UnkSoundManagerSingleton_80053164::Instance()) and spawns effect 0x129 at frame 0 through
     * fn_8005E418. Requires a live field_0x1C model with usable frame-0 storage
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
CHECK_SIZEOF(Weapon::BlackBarrel, 0x3C);

const char *BlackBarrel::s_name = "BlackBarrel";

static const UnkWeaponModelSubPart_80063828 s_barrelSubParts[1] = {
    {0x66, 0, 0},
};

static const UnkWeaponModelPart_8006465C s_weaponParts[4] = {
    {-1, 0x2328, 0x3, -1, 0, 0},
    {0x251C, -1, 0x6, 0x57, s_barrelSubParts, 1},
    {0x251C, -1, 0x4, -1, 0, 0},
    {0x251C, -1, 0x5, -1, 0, 0},
};

static const int s_weaponNumbers[2] = {0x2329, 0x2329};

static const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 4, s_weaponNumbers, 2};

static const UnkWeaponModelPart_8006465C s_itemParts[4] = {
    {-1, 0x801, 0x3, -1, 0, 0},
    {0x251C, -1, 0x6, 0x57, s_barrelSubParts, 1},
    {0x251C, -1, 0x4, -1, 0, 0},
    {0x251C, -1, 0x5, -1, 0, 0},
};

static const int s_itemNumbers[2] = {0x2328, 0x801};

static const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 4, s_itemNumbers, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline BlackBarrel::BlackBarrel(const boost::weak_ptr<CharInfo> &owner)
    : WeaponCannonBase(owner, kBlackBarrelType, &s_weaponModel) {}

void BlackBarrel::PlayShotEffects() {
    /* Matching workaround: the frame's matrix is a named local so MWCC copies fn_80063234's
     * return value through r0 before setting up fn_8040FB08. Revisit when another form with the
     * same code is found. */
    Fn8040Matrix34 *matrix = fn_80063234(field_0x1C, 0);
    Fn8040Vector3 position = fn_8040FB08(matrix);

    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x2019, &position, 0, 1, 0, 0);
    fn_8005E418(fn_80063234(field_0x1C, 0), 0x129, m_owner);
}

void BlackBarrel::Initialize() {
    printf("%s::Initialize\n", s_name);
    fn_8006B50C(0x57, 0);
    fn_8006B50C(0x66, 0);
    fn_8006B50C(0x3, 0);
    fn_8006B50C(0x6, 0);
    fn_8006B50C(0x4, 0);
    fn_8006B50C(0x5, 0);
    fn_80051CC8(kBlackBarrelBulletKind);
    fn_8005B760(kBlackBarrelType);
}

void BlackBarrel::Finalize() {
    printf("%s::Finalize\n", s_name);
    fn_80051C80(kBlackBarrelBulletKind);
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

/* The weapon description record for "BlackBarrel" (name inferred; USA 0x8051E7E4).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * storing 1.0f and 5.0f in __sinit. Revisit when the original initializer is found. */
UnkWeaponDescription_8005B9D4 g_blackBarrelDescription = {
    Weapon::BlackBarrel::s_name,
    Weapon::BlackBarrel::Create,
    Weapon::BlackBarrel::CreateItem,
    0,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    8,
    1,
    0x2003,
    1.0f,
    1.0f,
    1.0f,
};
