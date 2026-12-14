/* Weapon::EggGun (class name from RTTI, with Weapon::WeaponGunBase as its only direct base): a
 * gun weapon of type 7. File name inferred from the class. The names of the static and non-virtual
 * methods are inferred from the code. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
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

/* The weapon type and bullet kind of the EggGun. */
static const int kEggGunType = 7;
static const int kEggGunBulletKind = 7;

class EggGun : public WeaponGunBase {
  public:
    EggGun(const boost::weak_ptr<CharInfo> &owner);
    virtual ~EggGun();
    /* Forwards field_0x1C unchecked after construction; requires a live model. */
    virtual void fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation);
    /* Forwards field_0x1C unchecked after construction; requires a live model. */
    virtual void Update(float dt);
    /* Requires a live field_0x1C model with usable frame 0 storage. */
    virtual float Shoot(const Fn8040Vector3 &arg);
    /* Requires a live field_0x1C model with usable frame 0 storage. */
    virtual float ShootAt(const Fn8040Vector3 &arg, const Fn8040Vector3 &target);

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    /* Triggers fn_80063258(field_0x1C, 1), plays sound 0x200E at frame 0, and spawns effects
     * 0x147 at frame 0 and 0xD1 at frame 1. Requires a live field_0x1C model with usable frame
     * storage: fn_80063234(field_0x1C, 0) is dereferenced by fn_8040FB08, and frame 1 falls back
     * to frame 0 in fn_80063234 when absent. */
    void PlayShotEffects();

    static const char *s_name;
};
CHECK_SIZEOF(Weapon::EggGun, 0x3C);

const char *EggGun::s_name = "EggGun";

static const UnkWeaponModelPart_8006465C s_weaponParts[2] = {
    {-1, 0x2328, 0x32, -1, 0, 0},
    {0x233C, -1, 0x33, -1, 0, 0},
};

static const int s_weaponNumbers[2] = {0x2329, 0x2332};

static const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 2, s_weaponNumbers, 2};

static const UnkWeaponModelPart_8006465C s_itemParts[2] = {
    {-1, 0x801, 0x32, -1, 0, 0},
    {0x233C, -1, 0x33, -1, 0, 0},
};

static const int s_itemNumbers[2] = {0x2328, 0x801};

static const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 2, s_itemNumbers, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline EggGun::EggGun(const boost::weak_ptr<CharInfo> &owner) : WeaponGunBase(owner, kEggGunType) {
    field_0x1C = new UnkWeaponModel_800631FC(owner, &s_weaponModel);
}

EggGun::~EggGun() {
    delete field_0x1C;
}

void EggGun::fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    WeaponGunBase::fn_8005CFF0(position, rotation);
    fn_800632E8(field_0x1C, position, rotation);
}

void EggGun::Update(float dt) {
    WeaponGunBase::Update(dt);
    fn_800632A0(field_0x1C, dt);
}

float EggGun::Shoot(const Fn8040Vector3 &arg) {
    fn_80051C34(kEggGunBulletKind, fn_80069424(this, fn_80063234(field_0x1C, 0), arg));
    PlayShotEffects();
    fn_8005EB94(1);
    return -1.0f;
}

float EggGun::ShootAt(const Fn8040Vector3 &arg, const Fn8040Vector3 &target) {
    fn_80051C34(kEggGunBulletKind, fn_80069298(this, fn_80063234(field_0x1C, 0), arg, target));
    PlayShotEffects();
    fn_8005EB94(1);
    return -1.0f;
}

void EggGun::PlayShotEffects() {
    fn_80063258(field_0x1C, 1);

    /* Matching workaround: the frame's matrix is a named local so MWCC copies fn_80063234's
     * return value through r0 before setting up fn_8040FB08. Revisit when another form with the
     * same code is found. */
    Fn8040Matrix34 *matrix = fn_80063234(field_0x1C, 0);
    Fn8040Vector3 position = fn_8040FB08(matrix);

    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x200E, &position, 0, 1, 0, 0);
    fn_8005E418(fn_80063234(field_0x1C, 0), 0x147, m_owner);
    fn_8005E418(fn_80063234(field_0x1C, 1), 0xD1, m_owner);
}

WeaponBase *EggGun::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new EggGun(owner);
}

Item *EggGun::CreateItem() {
    return new Item(&s_itemModel);
}

void EggGun::Initialize() {
    printf("%s::Initialize\n", s_name);
    fn_8006B50C(0x32, 0);
    fn_8006B50C(0x33, 0);
    fn_80051CC8(kEggGunBulletKind);
    fn_8005B760(kEggGunType);
}

void EggGun::Finalize() {
    printf("%s::Finalize\n", s_name);
    fn_80051C80(kEggGunBulletKind);
}

} // namespace Weapon

GadgetTypeInfo lbl_80541E58 = {
    Weapon::EggGun::s_name,
    Weapon::EggGun::Initialize,
    Weapon::EggGun::Finalize,
    0,
    0,
    0x80,
    0xCE,
    4,
    0,
    0,
    0,
};

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * storing 1.0f and 5.0f in __sinit. Revisit when the original initializer is found. */
UnkWeaponDescription_8005B9D4 lbl_80541E7C = {
    Weapon::EggGun::s_name,
    Weapon::EggGun::Create,
    Weapon::EggGun::CreateItem,
    0,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    0x14,
    1,
    0x2004,
    1.0f,
    0.2f,
    0.0f,
};
