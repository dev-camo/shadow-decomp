/* Weapon::Bazooka (class name from RTTI, with Weapon::WeaponCannonBase as its only direct base):
 * a cannon weapon of type 0xD. File name inferred from the class. The names of the static and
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

/* The weapon type and bullet kind of the Bazooka. */
static const int kBazookaType = 0xD;
static const int kBazookaBulletKind = 0xD;

class Bazooka : public WeaponCannonBase {
  public:
    Bazooka(const boost::weak_ptr<CharInfo> &owner);
    virtual ~Bazooka();
    /* Overrides WeaponBase::fn_8005C0DC (which returns false) to return true. */
    virtual bool fn_8005C0DC();
    /* Triggers model action 1 via fn_80063258, plays sound 0x2015 at frame 0 (requiring a live
     * sound manager from UnkSoundManagerSingleton_80053164::Instance()), and spawns effects 0xF7
     * (at frame 0) and 0xFD (at frame 1, falling back to frame 0 when index 1 is out of range)
     * through fn_8005E418. Requires a live field_0x1C model with usable frame-0 storage
     * (fn_80063234(field_0x1C, 0) is dereferenced by fn_8040FB08, and fn_80063234(field_0x1C, 1)
     * returns frame 0's matrix when the model has fewer than two frames). When m_owner is live,
     * fn_8005E418 derives each effect's time-scale float pointer from offset 0x4 of the object at
     * CharInfo::field_0x60 and releases the owner lock before returning; that float storage must
     * remain valid while the effects are updated (an expired owner falls back to global storage).
     */
    virtual void PlayShotEffects();

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    static const char *s_name;
};
CHECK_SIZEOF(Weapon::Bazooka, 0x3C);

const char *Bazooka::s_name = "Bazooka";

static const UnkWeaponModelPart_8006465C s_weaponParts[2] = {
    {-1, 0x2328, 0x36, -1, 0, 0},
    {0x233C, -1, 0x37, -1, 0, 0},
};

static const int s_weaponNumbers[2] = {0x2329, 0x2332};

static const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 2, s_weaponNumbers, 2};

static const UnkWeaponModelPart_8006465C s_itemParts[2] = {
    {-1, 0x801, 0x36, -1, 0, 0},
    {0x233C, -1, 0x37, -1, 0, 0},
};

static const int s_itemNumbers[2] = {0x2328, 0x801};

static const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 2, s_itemNumbers, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline Bazooka::Bazooka(const boost::weak_ptr<CharInfo> &owner)
    : WeaponCannonBase(owner, kBazookaType, &s_weaponModel) {}

void Bazooka::PlayShotEffects() {
    fn_80063258(field_0x1C, 1);
    /* Matching workaround: the frame's matrix is a named local so MWCC copies fn_80063234's
     * return value through r0 before setting up fn_8040FB08. Revisit when another form with the
     * same code is found. */
    Fn8040Matrix34 *matrix = fn_80063234(field_0x1C, 0);
    Fn8040Vector3 position = fn_8040FB08(matrix);

    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x2015, &position, 0, 1, 0, 0);
    fn_8005E418(fn_80063234(field_0x1C, 0), 0xF7, m_owner);
    fn_8005E418(fn_80063234(field_0x1C, 1), 0xFD, m_owner);
}

void Bazooka::Initialize() {
    printf("%s::Initialize\n", s_name);
    fn_8006B50C(0x36, 0);
    fn_8006B50C(0x37, 0);
    fn_80051CC8(kBazookaBulletKind);
    fn_8005B760(kBazookaType);
}

void Bazooka::Finalize() {
    printf("%s::Finalize\n", s_name);
    fn_80051C80(kBazookaBulletKind);
}

WeaponBase *Bazooka::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new Bazooka(owner);
}

Item *Bazooka::CreateItem() {
    return new Item(&s_itemModel);
}

bool Bazooka::fn_8005C0DC() {
    return true;
}

Bazooka::~Bazooka() {}

} // namespace Weapon

/* The gadget type descriptor for "Bazooka" (name inferred; USA 0x8051E660). */
GadgetTypeInfo g_bazookaGadgetTypeInfo = {
    Weapon::Bazooka::s_name,
    Weapon::Bazooka::Initialize,
    Weapon::Bazooka::Finalize,
    0,
    0,
    0x80,
    0xDD,
    4,
    0,
    0,
    0,
};

/* The weapon description record for "Bazooka" (name inferred; USA 0x8051E684).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * storing 1.0f and 5.0f in __sinit. Revisit when the original initializer is found. */
UnkWeaponDescription_8005B9D4 g_bazookaDescription = {
    Weapon::Bazooka::s_name,
    Weapon::Bazooka::Create,
    Weapon::Bazooka::CreateItem,
    0,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    6,
    1,
    0x2002,
    1.0f,
    1.0f,
    1.0f,
};
