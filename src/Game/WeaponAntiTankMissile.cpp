/* Weapon::AntiTankMissile (class name from RTTI, with Weapon::WeaponLockonBase as its only direct
 * base): a lock-on weapon of type 0x12 (lock-on type 1). File name inferred from the class. The
 * names of the static and non-virtual methods are inferred from the code. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/GadgetTypeInfo.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWeaponModel_800631FC.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponLockonBase.h"
#include "Game/fn_8005E418.h"
#include "Game/fn_8006_resource_list.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

/* The lock-on type, weapon type, and bullet kind of the AntiTankMissile. */
static const int kAntiTankMissileLockonType = 1;
static const int kAntiTankMissileType = 0x12;
static const int kAntiTankMissileBulletKind = 0x12;

class AntiTankMissile : public WeaponLockonBase {
  public:
    AntiTankMissile(const boost::weak_ptr<CharInfo> &owner);
    virtual ~AntiTankMissile();
    /* Forwards field_0x1C unchecked after construction; requires a live model. */
    virtual void fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation);
    /* Advances the base lock-on weapon and field_0x1C model by dt, updates lock-on tracking from
     * frame 1 (fn_80063234 falls back to frame 0 when index 1 is out of range) with range
     * fn_80051AC8(field_0x14), and advances the lock-on timer. Requires a live field_0x1C model
     * with usable frame-0 storage. */
    virtual void Update(float dt);
    /* Overrides WeaponBase::fn_8005C0DC (which returns false) to return true. */
    virtual bool fn_8005C0DC();
    /* Plays lock-on sound 0x201D (requiring a live sound manager from
     * UnkSoundManagerSingleton_80053164::Instance()). */
    virtual void fn_80276BB4();
    /* Fires a missile from frame 2 (falling back to frame 0 when index 2 is out of range), plays
     * shot effects, and advances lock-on shot state. Requires a live field_0x1C model with usable
     * frame-0 storage and the PlayShotEffects preconditions. */
    virtual float fn_80276BE4(const boost::shared_ptr<LockonTarget> &target, int frameIndex);

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    /* Plays sound 0x201E at frame 0 (requiring a live sound manager from
     * UnkSoundManagerSingleton_80053164::Instance()) and spawns effects 0x166 (at frame 2, falling
     * back to frame 0 when index 2 is out of range) and 0x169 (at frame 0) through fn_8005E418.
     * Requires a live field_0x1C model with usable frame-0 storage (fn_80063234(field_0x1C, 0) is
     * dereferenced by fn_8040FB08, and fn_80063234(field_0x1C, 2) returns frame 0's matrix when the
     * model has fewer than three frames). When m_owner is live, fn_8005E418 derives each effect's
     * time-scale float pointer from offset 0x4 of the object at CharInfo::field_0x60 and releases
     * the owner lock before returning; that float storage must remain valid while the effects are
     * updated (an expired owner falls back to global storage). */
    void PlayShotEffects();

    static const char *s_name;
};
CHECK_SIZEOF(Weapon::AntiTankMissile, 0x3C);

const char *AntiTankMissile::s_name = "AntiTankMissile";

static const UnkWeaponModelPart_8006465C s_weaponParts[2] = {
    {-1, 0x2328, 0x41, -1, 0, 0},
    {0x233C, -1, 0x42, -1, 0, 0},
};

static const int s_weaponNumbers[3] = {0x2332, 0x2346, 0x2329};

static const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 2, s_weaponNumbers, 3};

static const UnkWeaponModelPart_8006465C s_itemParts[2] = {
    {-1, 0x801, 0x41, -1, 0, 0},
    {0x233C, -1, 0x42, -1, 0, 0},
};

static const int s_itemNumbers[2] = {0x2328, 0x801};

static const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 2, s_itemNumbers, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline AntiTankMissile::AntiTankMissile(const boost::weak_ptr<CharInfo> &owner)
    : WeaponLockonBase(owner, kAntiTankMissileLockonType, kAntiTankMissileType) {
    field_0x1C = new UnkWeaponModel_800631FC(owner, &s_weaponModel);
}

void AntiTankMissile::Initialize() {
    printf("%s::Initialize\n", s_name);
    fn_8006B50C(0x41, 0);
    fn_8006B50C(0x42, 0);
    fn_80051CC8(kAntiTankMissileBulletKind);
    fn_8005B760(kAntiTankMissileType);
}

void AntiTankMissile::Finalize() {
    printf("%s::Finalize\n", s_name);
    fn_80051C80(kAntiTankMissileBulletKind);
}

AntiTankMissile::~AntiTankMissile() {
    delete field_0x1C;
}

void AntiTankMissile::fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    WeaponLockonBase::fn_8005CFF0(position, rotation);
    fn_800632E8(field_0x1C, position, rotation);
}

void AntiTankMissile::Update(float dt) {
    WeaponLockonBase::fn_8005FAF0(dt);
    fn_800632A0(field_0x1C, dt);
    fn_8005F854(fn_80063234(field_0x1C, 1), fn_80051AC8(field_0x14));
    fn_8005FACC(dt);
}

float AntiTankMissile::fn_80276BE4(const boost::shared_ptr<LockonTarget> &target, int frameIndex) {
    (void)frameIndex;
    fn_80051C34(field_0x14, fn_800690E4(this, fn_80063234(field_0x1C, 2), target));
    PlayShotEffects();
    fn_8005F878(1);
    return 0.25f;
}

void AntiTankMissile::fn_80276BB4() {
    fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x201D, 0, 0);
}

void AntiTankMissile::PlayShotEffects() {
    /* Matching workaround: the frame's matrix is a named local so MWCC copies fn_80063234's
     * return value through r0 before setting up fn_8040FB08. Revisit when another form with the
     * same code is found. */
    Fn8040Matrix34 *matrix = fn_80063234(field_0x1C, 0);
    Fn8040Vector3 position = fn_8040FB08(matrix);

    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x201E, &position, 0, 1, 0, 0);
    fn_8005E418(fn_80063234(field_0x1C, 2), 0x166, m_owner);
    fn_8005E418(fn_80063234(field_0x1C, 0), 0x169, m_owner);
}

WeaponBase *AntiTankMissile::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new AntiTankMissile(owner);
}

Item *AntiTankMissile::CreateItem() {
    return new Item(&s_itemModel);
}

bool AntiTankMissile::fn_8005C0DC() {
    return true;
}

} // namespace Weapon

/* The gadget type descriptor for "AntiTankMissile" (name inferred; USA 0x8051E4C8). */
GadgetTypeInfo g_antiTankMissileGadgetTypeInfo = {
    Weapon::AntiTankMissile::s_name,
    Weapon::AntiTankMissile::Initialize,
    Weapon::AntiTankMissile::Finalize,
    0,
    0,
    0x80,
    0xE6,
    4,
    0,
    0,
    0,
};

/* The weapon description record for "AntiTankMissile" (name inferred; USA 0x8051E4EC).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * storing 1.0f and 5.0f in __sinit. Revisit when the original initializer is found. */
UnkWeaponDescription_8005B9D4 g_antiTankMissileDescription = {
    Weapon::AntiTankMissile::s_name,
    Weapon::AntiTankMissile::Create,
    Weapon::AntiTankMissile::CreateItem,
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
