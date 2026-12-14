/* Weapon::AntiAircraftRifle (class name from RTTI, with Weapon::WeaponGunBase as its only direct
 * base): a gun weapon of type 4. File name inferred from the class. The names of the static and
 * non-virtual methods are inferred from the code. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/CharInfo.h"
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

/* The weapon type and bullet kind of the AntiAircraftRifle. */
static const int kAntiAircraftRifleType = 4;
static const int kAntiAircraftRifleBulletKind = 4;

class AntiAircraftRifle : public WeaponGunBase {
  public:
    AntiAircraftRifle(const boost::weak_ptr<CharInfo> &owner);
    virtual ~AntiAircraftRifle();
    /* Forwards field_0x1C unchecked after construction; requires a live model. */
    virtual void fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation);
    /* Forwards field_0x1C unchecked after construction; requires a live model. */
    virtual void Update(float dt);
    /* Fires a bullet of kind field_0x14 from frame 0, plays shot effects at frame 0 (with
     * lbl_805EF980) and effect 0xDE at frame 1 (falling back to frame 0 when index 1 is out of
     * range), and advances shot state. Requires a live field_0x1C model with usable frame-0
     * storage and the PlayShotEffects preconditions. When m_owner is live, fn_8005E418 derives
     * effect 0xDE's time-scale float pointer from offset 0x4 of the object at CharInfo::field_0x60
     * and releases the owner lock before returning; that float storage must remain valid while the
     * effect is updated (an expired owner falls back to global storage). */
    virtual float Shoot(const Fn8040Vector3 &arg);
    /* Fires a targeted bullet of kind field_0x14 from frame 0, plays shot effects at frame 0 (with
     * lbl_805EF980) and effect 0xDE at frame 1 (falling back to frame 0 when index 1 is out of
     * range), and advances shot state. Requires a live field_0x1C model with usable frame-0
     * storage and the PlayShotEffects preconditions. When m_owner is live, fn_8005E418 derives
     * effect 0xDE's time-scale float pointer from offset 0x4 of the object at CharInfo::field_0x60
     * and releases the owner lock before returning; that float storage must remain valid while the
     * effect is updated (an expired owner falls back to global storage). */
    virtual float ShootAt(const Fn8040Vector3 &arg, const Fn8040Vector3 &target);

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    /* Plays sound 0x200B at matrix's translation (requiring a non-null matrix and a live sound
     * manager from UnkSoundManagerSingleton_80053164::Instance()) and spawns effect 0x158 at matrix
     * through fn_8005E418. When owner is live, fn_8005E418 derives the effect's time-scale float
     * pointer from offset 0x4 of the object at CharInfo::field_0x60 and releases the owner lock
     * before returning; that float storage must remain valid while the effect is updated (an
     * expired owner falls back to global storage). */
    static void PlayShotEffects(const Fn8040Matrix34 *matrix,
                                const boost::weak_ptr<CharInfo> &owner);
    /* Forwards matrix and lbl_805EF980 to PlayShotEffects (same matrix and sound-manager
     * preconditions). */
    static void PlayShotEffectsAt(const Fn8040Matrix34 *matrix);

    static const char *s_name;
};
CHECK_SIZEOF(Weapon::AntiAircraftRifle, 0x3C);

const char *AntiAircraftRifle::s_name = "AntiAircraftRifle";

static const UnkWeaponModelPart_8006465C s_weaponParts[1] = {
    {-1, 0x2328, 0x3C, -1, 0, 0},
};

static const int s_weaponNumbers[2] = {0x2329, 0x2332};

static const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 1, s_weaponNumbers, 2};

static const UnkWeaponModelPart_8006465C s_itemParts[1] = {
    {-1, 0x801, 0x3C, -1, 0, 0},
};

static const int s_itemNumbers[2] = {0x2328, 0x801};

static const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 1, s_itemNumbers, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline AntiAircraftRifle::AntiAircraftRifle(const boost::weak_ptr<CharInfo> &owner)
    : WeaponGunBase(owner, kAntiAircraftRifleType) {
    field_0x1C = new UnkWeaponModel_800631FC(owner, &s_weaponModel);
}

AntiAircraftRifle::~AntiAircraftRifle() {
    delete field_0x1C;
}

void AntiAircraftRifle::fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    WeaponGunBase::fn_8005CFF0(position, rotation);
    fn_800632E8(field_0x1C, position, rotation);
}

void AntiAircraftRifle::Update(float dt) {
    WeaponGunBase::Update(dt);
    fn_800632A0(field_0x1C, dt);
}

float AntiAircraftRifle::Shoot(const Fn8040Vector3 &arg) {
    fn_80051C34(field_0x14, fn_80069424(this, fn_80063234(field_0x1C, 0), arg));
    PlayShotEffects(fn_80063234(field_0x1C, 0), lbl_805EF980);
    fn_8005E418(fn_80063234(field_0x1C, 1), 0xDE, m_owner);
    fn_8005EB94(1);
    return 1.0f / 6.0f;
}

float AntiAircraftRifle::ShootAt(const Fn8040Vector3 &arg, const Fn8040Vector3 &target) {
    fn_80051C34(field_0x14, fn_80069298(this, fn_80063234(field_0x1C, 0), arg, target));
    PlayShotEffects(fn_80063234(field_0x1C, 0), lbl_805EF980);
    fn_8005E418(fn_80063234(field_0x1C, 1), 0xDE, m_owner);
    fn_8005EB94(1);
    return 1.0f / 6.0f;
}

void AntiAircraftRifle::PlayShotEffects(const Fn8040Matrix34 *matrix,
                                        const boost::weak_ptr<CharInfo> &owner) {
    /* fn_8040FB08 only reads matrix's translation column (USA (GUPE8P) 0x8040FB08). */
    Fn8040Vector3 position = fn_8040FB08(const_cast<Fn8040Matrix34 *>(matrix));
    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x200B, &position, 0, 1, 0, 0);
    fn_8005E418(matrix, 0x158, owner);
}

void AntiAircraftRifle::Initialize() {
    printf("%s::Initialize\n", s_name);
    fn_8006B50C(0x3C, 0);
    fn_80051CC8(kAntiAircraftRifleBulletKind);
    fn_8005B760(kAntiAircraftRifleType);
}

void AntiAircraftRifle::Finalize() {
    printf("%s::Finalize\n", s_name);
    fn_80051C80(kAntiAircraftRifleBulletKind);
}

WeaponBase *AntiAircraftRifle::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new AntiAircraftRifle(owner);
}

Item *AntiAircraftRifle::CreateItem() {
    return new Item(&s_itemModel);
}

void AntiAircraftRifle::PlayShotEffectsAt(const Fn8040Matrix34 *matrix) {
    PlayShotEffects(matrix, lbl_805EF980);
}

} // namespace Weapon

/* The gadget type descriptor for "AntiAircraftRifle" (name inferred; USA 0x8051E410). */
GadgetTypeInfo g_antiAircraftRifleGadgetTypeInfo = {
    Weapon::AntiAircraftRifle::s_name,
    Weapon::AntiAircraftRifle::Initialize,
    Weapon::AntiAircraftRifle::Finalize,
    0,
    0,
    0x80,
    0xCB,
    4,
    0,
    0,
    0,
};

/* The weapon description record for "AntiAircraftRifle" (name inferred; USA 0x8051E434).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * storing 1.0f and 5.0f in __sinit. Revisit when the original initializer is found. */
UnkWeaponDescription_8005B9D4 g_antiAircraftRifleDescription = {
    Weapon::AntiAircraftRifle::s_name,
    Weapon::AntiAircraftRifle::Create,
    Weapon::AntiAircraftRifle::CreateItem,
    Weapon::AntiAircraftRifle::PlayShotEffectsAt,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    0x1E,
    1,
    0x2002,
    0.66666f,
    0.5f,
    0.0f,
};
