/* LaserRifle (class name from RTTI, with Weapon::WeaponLaserBase as its direct base). The file
 * name and unnamed namespace come from the RTTI name "@unnamed@WeaponLaserRifle_cpp@::LaserRifle".
 * The out-of-line copies of WeaponLaserBase's constructor and destructor and of
 * UnkParams_80051D10's copy constructor follow their first callers here. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/GadgetTypeInfo.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWeaponModel_800631FC.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponLaserBase.h"
#include "Game/fn_8005E418.h"
#include "Game/fn_8006_resource_list.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <cstdio>

namespace {

const int kLaserRifleType = 0x19;

class LaserRifle : public Weapon::WeaponLaserBase {
  public:
    LaserRifle(const boost::weak_ptr<CharInfo> &owner,
               const UnkWeaponModelDesc_8006465C *modelDesc);
    virtual ~LaserRifle();
    virtual void fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation);
    virtual void Update(float dt);
    virtual float Shoot(const Fn8040Vector3 &arg);
    virtual float ShootAt(const Fn8040Vector3 &arg, const Fn8040Vector3 &target);

    float Fire(const UnkParams_80051D10 &params);
    void PlayShotEffects();

    static Weapon::WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItem();

    static const char *s_name;
};
CHECK_SIZEOF(LaserRifle, 0x48);

const char *LaserRifle::s_name = "LaserRifle";

const UnkWeaponModelPart_8006465C s_weaponParts[3] = {
    {-1, 0x2328, 0x3E, -1, 0, 0},
    {0x251C, -1, 0x3F, -1, 0, 0},
    {0x251C, -1, 0x40, -1, 0, 0},
};

const int s_weaponNumbers[1] = {0x2329};

const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 3, s_weaponNumbers, 1};

const UnkWeaponModelPart_8006465C s_itemParts[3] = {
    {-1, 0x801, 0x3E, -1, 0, 0},
    {0x251C, -1, 0x3F, -1, 0, 0},
    {0x251C, -1, 0x40, -1, 0, 0},
};

const int s_itemNumbers[2] = {0x2328, 0x801};

const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 3, s_itemNumbers, 2};

LaserRifle::LaserRifle(const boost::weak_ptr<CharInfo> &owner,
                       const UnkWeaponModelDesc_8006465C *modelDesc)
    : Weapon::WeaponLaserBase(owner, kLaserRifleType) {
    field_0x18 = 6;
    field_0x1C = new UnkWeaponModel_800631FC(owner, modelDesc);
}

LaserRifle::~LaserRifle() {
    delete field_0x1C;
}

/* fn_8005CFF0 and Update require a non-null field_0x1C (successful model allocation in the
 * constructor); fn_8005CFF0 also requires non-null position and rotation inputs (forwarded to
 * WeaponBase::fn_8005CFF0 and fn_800632E8). */
void LaserRifle::fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    Weapon::WeaponBase::fn_8005CFF0(position, rotation);
    fn_800632E8(field_0x1C, position, rotation);
}

void LaserRifle::Update(float dt) {
    Weapon::WeaponGunBase::Update(dt);
    fn_800632A0(field_0x1C, dt);
}

/* Shoot and ShootAt build the shot's parameters, copy field_0x3C into them and pass them to Fire.
 * Fire passes them to fn_80051C34, which calls the bullet factory only when the table entry for
 * type 0x19 and its creation function exist; whatever happens there, Fire then requests the sound
 * and the effect (PlayShotEffects), calls fn_8005EB94(1) and returns -1.0f. All four require a
 * non-null field_0x1C with usable frame 0 storage (fn_80063234(field_0x1C, 0)) and a live sound
 * manager from UnkSoundManagerSingleton_80053164::Instance() (passed directly to fn_801D53C4). The
 * effect that fn_8005E418 creates borrows its time-scale float from fn_8005E4B8(m_owner): for a
 * live owner, the float 4 bytes into the object that the word at 0x60 of the owner's character info
 * points to; for an expired owner, the global one 0x1C bytes into lbl_8057D6A0. Nothing keeps that
 * object alive, so its float must stay valid for as long as the effect is updated. */
float LaserRifle::Shoot(const Fn8040Vector3 &arg) {
    UnkParams_80051D10 params = fn_80069424(this, fn_80063234(field_0x1C, 0), arg);
    params.field_0x38 = field_0x3C;
    return Fire(params);
}

float LaserRifle::ShootAt(const Fn8040Vector3 &arg, const Fn8040Vector3 &target) {
    UnkParams_80051D10 params = fn_80069298(this, fn_80063234(field_0x1C, 0), arg, target);
    params.field_0x38 = field_0x3C;
    return Fire(params);
}

float LaserRifle::Fire(const UnkParams_80051D10 &params) {
    fn_80051C34(kLaserRifleType, params);
    PlayShotEffects();
    fn_8005EB94(1);
    return -1.0f;
}

void LaserRifle::PlayShotEffects() {
    /* Matching workaround: named matrix local matches the original's mr r0, r3 / mr r4, r0 before
     * fn_8040FB08 (same pattern as WeaponReflector.cpp). Revisit when another form with the same
     * code is found. */
    Fn8040Matrix34 *matrix = fn_80063234(field_0x1C, 0);
    Fn8040Vector3 position = fn_8040FB08(matrix);
    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x2028, &position, 0, 1, 0, 0);
    fn_8005E418(fn_80063234(field_0x1C, 0), 0x1A0, m_owner);
}

} // namespace

extern "C" void fn_802215A8(void) {
    std::printf("%s::Initialize\n", LaserRifle::s_name);
    fn_8006B50C(0x3E, 0);
    fn_8006B50C(0x3F, 0);
    fn_8006B50C(0x40, 0);
    fn_80051CC8(kLaserRifleType);
    fn_8005B760(kLaserRifleType);
}

extern "C" void fn_80221570(void) {
    std::printf("%s::Finalize\n", LaserRifle::s_name);
    fn_80051C80(kLaserRifleType);
}

namespace {

Weapon::WeaponBase *LaserRifle::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new LaserRifle(owner, &s_weaponModel);
}

Weapon::Item *LaserRifle::CreateItem() {
    return new Weapon::Item(&s_itemModel);
}

} // namespace

GadgetTypeInfo g_laserRifleGadgetTypeInfo = {
    LaserRifle::s_name, fn_802215A8, fn_80221570, 0, 0, 0x80, 0x00F1, 4, 0, 0, 0,
};

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the startup-initialized 1.0f and
 * 5.0f fields in g_laserRifleDescription (same pattern as WeaponReflector.cpp). Revisit when the
 * original initializer is found. */
UnkWeaponDescription_8005B9D4 g_laserRifleDescription = {
    LaserRifle::s_name,
    LaserRifle::Create,
    LaserRifle::CreateItem,
    0,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    20,
    1,
    0x2002,
    0.5f,
    0.4f,
    0.0f,
};
