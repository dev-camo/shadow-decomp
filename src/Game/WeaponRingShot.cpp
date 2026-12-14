/* Weapon::RingShot (class name from RTTI, with Weapon::WeaponGunBase as its only direct base): a
 * gun weapon of type 0xA. File name inferred from the class. The names of the static and
 * non-virtual methods are inferred from the code. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/GadgetTypeInfo.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWeaponModel_800631FC.h"
#include "Game/WeaponGunBase.h"
#include "Game/WeaponItem.h"
#include "Game/fn_8005E418.h"
#include "Game/fn_8006_resource_list.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

/* The weapon type and bullet kind of the RingShot. */
static const int kRingShotType = 0xA;
static const int kRingShotBulletKind = 0xA;

class RingShot : public WeaponGunBase {
  public:
    RingShot(const boost::weak_ptr<CharInfo> &owner);
    virtual ~RingShot();
    /* Forwards field_0x1C unchecked after construction; requires a live model. */
    virtual void fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation);
    /* Forwards field_0x1C unchecked after construction; requires a live model. */
    virtual void Update(float dt);
    /* Fires a bullet from frame 0, plays shot effects, and advances shot state. Requires a live
     * field_0x1C model with usable frame-0 storage and the PlayShotEffects preconditions. */
    virtual float Shoot(const Fn8040Vector3 &arg);
    /* Fires a targeted bullet from frame 0, plays shot effects, and advances shot state. Requires
     * a live field_0x1C model with usable frame-0 storage and the PlayShotEffects preconditions. */
    virtual float ShootAt(const Fn8040Vector3 &arg, const Fn8040Vector3 &target);

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    /* Plays sound 0x2011 at frame 0 (requiring a live sound manager from
     * UnkSoundManagerSingleton_80053164::Instance()) and spawns effect 0x19B at frame 0 through
     * fn_8005E418. Requires a live field_0x1C model with usable frame-0 storage
     * (fn_80063234(field_0x1C, 0) is dereferenced by fn_8040FB08). When m_owner is live,
     * fn_8005E418 derives the effect's time-scale float pointer from offset 0x4 of the object at
     * CharInfo::field_0x60 and releases the owner lock before returning; that float storage must
     * remain valid while the effect is updated (an expired owner falls back to global storage). */
    void PlayShotEffects();

    static const char *s_name;
};
CHECK_SIZEOF(Weapon::RingShot, 0x3C);

const char *RingShot::s_name = "RingShot";

static const UnkWeaponModelSubPart_80063828 s_ringShotSubParts[1] = {
    {0x6A, 0, 0},
};

static const UnkWeaponModelPart_8006465C s_weaponParts[3] = {
    {-1, 0x2328, 0x10, -1, 0, 0},
    {0x251C, -1, 0x11, 0x5B, s_ringShotSubParts, 1},
    {0x251C, -1, 0x12, -1, 0, 0},
};

static const int s_weaponNumbers[1] = {0x2329};

static const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 3, s_weaponNumbers, 1};

static const UnkWeaponModelPart_8006465C s_itemParts[3] = {
    {-1, 0x2328, 0x10, -1, 0, 0},
    {0x251C, -1, 0x11, 0x5B, s_ringShotSubParts, 1},
    {0x251C, -1, 0x12, -1, 0, 0},
};

static const int s_itemNumbers[2] = {0x2328, 0x801};

static const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 3, s_itemNumbers, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline RingShot::RingShot(const boost::weak_ptr<CharInfo> &owner)
    : WeaponGunBase(owner, kRingShotType) {
    field_0x1C = new UnkWeaponModel_800631FC(owner, &s_weaponModel);
}

RingShot::~RingShot() {
    delete field_0x1C;
}

void RingShot::fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    WeaponGunBase::fn_8005CFF0(position, rotation);
    fn_800632E8(field_0x1C, position, rotation);
}

void RingShot::Update(float dt) {
    WeaponGunBase::Update(dt);
    fn_800632A0(field_0x1C, dt);
}

float RingShot::Shoot(const Fn8040Vector3 &arg) {
    fn_80051C34(kRingShotBulletKind, fn_80069424(this, fn_80063234(field_0x1C, 0), arg));
    PlayShotEffects();
    fn_8005EB94(1);
    return 1.0f;
}

float RingShot::ShootAt(const Fn8040Vector3 &arg, const Fn8040Vector3 &target) {
    fn_80051C34(kRingShotBulletKind, fn_80069298(this, fn_80063234(field_0x1C, 0), arg, target));
    PlayShotEffects();
    fn_8005EB94(1);
    return 1.0f;
}

void RingShot::PlayShotEffects() {
    /* Matching workaround: the frame's matrix is a named local so MWCC copies fn_80063234's
     * return value through r0 before setting up fn_8040FB08. Revisit when another form with the
     * same code is found. */
    Fn8040Matrix34 *matrix = fn_80063234(field_0x1C, 0);
    Fn8040Vector3 position = fn_8040FB08(matrix);

    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x2011, &position, 0, 1, 0, 0);
    fn_8005E418(fn_80063234(field_0x1C, 0), 0x19B, m_owner);
}

void RingShot::Initialize() {
    printf("%s::Initialize\n", s_name);
    fn_8006B50C(0x10, 0);
    fn_8006B50C(0x11, 0);
    fn_8006B50C(0x12, 0);
    fn_8006B50C(0x5B, 0);
    fn_8006B50C(0x6A, 0);
    fn_80051CC8(kRingShotBulletKind);
    fn_8005B760(kRingShotType);
}

void RingShot::Finalize() {
    printf("%s::Finalize\n", s_name);
    fn_80051C80(kRingShotBulletKind);
}

WeaponBase *RingShot::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new RingShot(owner);
}

Item *RingShot::CreateItem() {
    return new Item(&s_itemModel);
}

} // namespace Weapon

/* The gadget type descriptor for "RingShot" (name inferred; USA 0x8051EDA8). */
GadgetTypeInfo g_ringShotGadgetTypeInfo = {
    Weapon::RingShot::s_name,
    Weapon::RingShot::Initialize,
    Weapon::RingShot::Finalize,
    0,
    0,
    0x80,
    0xD1,
    4,
    0,
    0,
    0,
};

/* The weapon description record for "RingShot" (name inferred; USA 0x8051EDCC).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * storing 1.0f and 5.0f in __sinit. Revisit when the original initializer is found. */
UnkWeaponDescription_8005B9D4 g_ringShotDescription = {
    Weapon::RingShot::s_name,
    Weapon::RingShot::Create,
    Weapon::RingShot::CreateItem,
    0,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    0x14,
    3,
    0x2003,
    0.0f,
    0.2f,
    0.0f,
};
