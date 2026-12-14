/* Weapon::LightShot (class name from RTTI, with Weapon::WeaponGunBase as its only direct base):
 * a gun weapon of type 8. File name inferred from the class. The names of the static and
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

/* The weapon type and bullet kind of the LightShot. */
static const int kLightShotType = 8;
static const int kLightShotBulletKind = 8;

class LightShot : public WeaponGunBase {
  public:
    LightShot(const boost::weak_ptr<CharInfo> &owner);
    virtual ~LightShot();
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

    /* Plays sound 0x200F at frame 0 (requiring a live sound manager from
     * UnkSoundManagerSingleton_80053164::Instance()) and spawns effect 0x15E at frame 0 through
     * fn_8005E418. Requires a live field_0x1C model with usable frame-0 storage
     * (fn_80063234(field_0x1C, 0) is dereferenced by fn_8040FB08). When m_owner is live,
     * fn_8005E418 derives the effect's time-scale float pointer from offset 0x4 of the object at
     * CharInfo::field_0x60 and releases the owner lock before returning; that float storage must
     * remain valid while the effect is updated (an expired owner falls back to global storage). */
    void PlayShotEffects();

    static const char *s_name;
};
CHECK_SIZEOF(Weapon::LightShot, 0x3C);

const char *LightShot::s_name = "LightShot";

static const UnkWeaponModelSubPart_80063828 s_subParts[1] = {
    {0x68, 0, 0},
};

static const UnkWeaponModelPart_8006465C s_weaponParts[2] = {
    {-1, 0x2328, 0xB, -1, 0, 0},
    {0x251C, -1, 0xC, 0x59, s_subParts, 1},
};

static const int s_weaponNumbers[1] = {0x2329};

static const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 2, s_weaponNumbers, 1};

static const UnkWeaponModelPart_8006465C s_itemParts[2] = {
    {-1, 0x801, 0xB, -1, 0, 0},
    {0x251C, -1, 0xC, 0x59, s_subParts, 1},
};

static const int s_itemNumbers[2] = {0x2328, 0x801};

static const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 2, s_itemNumbers, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline LightShot::LightShot(const boost::weak_ptr<CharInfo> &owner)
    : WeaponGunBase(owner, kLightShotType) {
    field_0x1C = new UnkWeaponModel_800631FC(owner, &s_weaponModel);
}

LightShot::~LightShot() {
    delete field_0x1C;
}

void LightShot::fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    WeaponGunBase::fn_8005CFF0(position, rotation);
    fn_800632E8(field_0x1C, position, rotation);
}

void LightShot::Update(float dt) {
    WeaponGunBase::Update(dt);
    fn_800632A0(field_0x1C, dt);
}

float LightShot::Shoot(const Fn8040Vector3 &arg) {
    fn_80051C34(kLightShotBulletKind, fn_80069424(this, fn_80063234(field_0x1C, 0), arg));
    PlayShotEffects();
    fn_8005EB94(1);
    return 0.5f;
}

float LightShot::ShootAt(const Fn8040Vector3 &arg, const Fn8040Vector3 &target) {
    fn_80051C34(kLightShotBulletKind, fn_80069298(this, fn_80063234(field_0x1C, 0), arg, target));
    PlayShotEffects();
    fn_8005EB94(1);
    return 0.5f;
}

void LightShot::PlayShotEffects() {
    /* Matching workaround: the frame's matrix is a named local so MWCC copies fn_80063234's
     * return value through r0 before setting up fn_8040FB08. Revisit when another form with the
     * same code is found. */
    Fn8040Matrix34 *matrix = fn_80063234(field_0x1C, 0);
    Fn8040Vector3 position = fn_8040FB08(matrix);

    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x200F, &position, 0, 1, 0, 0);
    fn_8005E418(fn_80063234(field_0x1C, 0), 0x15E, m_owner);
}

void LightShot::Initialize() {
    printf("%s::Initialize\n", s_name);
    fn_8006B50C(0xB, 0);
    fn_8006B50C(0xC, 0);
    fn_8006B50C(0x59, 0);
    fn_8006B50C(0x68, 0);
    fn_80051CC8(kLightShotBulletKind);
    fn_8005B760(kLightShotType);
}

void LightShot::Finalize() {
    printf("%s::Finalize\n", s_name);
    fn_80051C80(kLightShotBulletKind);
}

WeaponBase *LightShot::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new LightShot(owner);
}

Item *LightShot::CreateItem() {
    return new Item(&s_itemModel);
}

} // namespace Weapon

/* The gadget type descriptor for "LightShot" (name inferred; USA 0x8051EC38). */
GadgetTypeInfo g_lightShotGadgetTypeInfo = {
    Weapon::LightShot::s_name,
    Weapon::LightShot::Initialize,
    Weapon::LightShot::Finalize,
    0,
    0,
    0x80,
    0xCF,
    4,
    0,
    0,
    0,
};

/* The weapon description record for "LightShot" (name inferred; USA 0x8051EC5C).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * storing 1.0f and 5.0f in __sinit. Revisit when the original initializer is found. */
UnkWeaponDescription_8005B9D4 g_lightShotDescription = {
    Weapon::LightShot::s_name,
    Weapon::LightShot::Create,
    Weapon::LightShot::CreateItem,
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
