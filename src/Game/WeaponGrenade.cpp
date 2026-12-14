/* Weapon::Grenade (class name from RTTI, with Weapon::WeaponCannonBase as its only direct base):
 * a cannon weapon of type 0xC. File name inferred from the class. The names of the static and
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

/* The weapon type and bullet kind of the Grenade. */
static const int kGrenadeType = 0xC;
static const int kGrenadeBulletKind = 0xC;

class Grenade : public WeaponCannonBase {
  public:
    Grenade(const boost::weak_ptr<CharInfo> &owner);
    virtual ~Grenade();
    /* Plays sound 0x2013 at frame 0 (requiring a live sound manager from
     * UnkSoundManagerSingleton_80053164::Instance()) and spawns effect 0xF2 at frame 0 through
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
CHECK_SIZEOF(Weapon::Grenade, 0x3C);

const char *Grenade::s_name = "Grenade";

static const UnkWeaponModelPart_8006465C s_weaponParts[1] = {
    {-1, 0x2328, 0x35, -1, 0, 0},
};

static const int s_weaponNumbers[1] = {0x2329};

static const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 1, s_weaponNumbers, 1};

static const UnkWeaponModelPart_8006465C s_itemParts[1] = {
    {-1, 0x801, 0x35, -1, 0, 0},
};

static const int s_itemNumbers[2] = {0x2328, 0x801};

static const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 1, s_itemNumbers, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline Grenade::Grenade(const boost::weak_ptr<CharInfo> &owner)
    : WeaponCannonBase(owner, kGrenadeType, &s_weaponModel) {}

void Grenade::PlayShotEffects() {
    /* Matching workaround: the frame's matrix is a named local so MWCC copies fn_80063234's
     * return value through r0 before setting up fn_8040FB08. Revisit when another form with the
     * same code is found. */
    Fn8040Matrix34 *matrix = fn_80063234(field_0x1C, 0);
    Fn8040Vector3 position = fn_8040FB08(matrix);

    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x2013, &position, 0, 1, 0, 0);
    fn_8005E418(fn_80063234(field_0x1C, 0), 0xF2, m_owner);
}

void Grenade::Initialize() {
    printf("%s::Initialize\n", s_name);
    fn_8006B50C(0x35, 0);
    fn_80051CC8(kGrenadeBulletKind);
    fn_8005B760(kGrenadeType);
}

void Grenade::Finalize() {
    printf("%s::Finalize\n", s_name);
    fn_80051C80(kGrenadeBulletKind);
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

/* The weapon description record for "Grenade" (name inferred; USA 0x8051EA8C).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * storing 1.0f and 5.0f in __sinit. Revisit when the original initializer is found. */
UnkWeaponDescription_8005B9D4 g_grenadeDescription = {
    Weapon::Grenade::s_name,
    Weapon::Grenade::Create,
    Weapon::Grenade::CreateItem,
    0,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    6,
    1,
    0x2002,
    0.0f,
    1.0f,
    1.0f,
};
