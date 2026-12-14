/* Reflector (class name from RTTI, with Weapon::WeaponLaserBase as its direct base). The file name
 * and unnamed namespace come from the RTTI name "@unnamed@WeaponReflector_cpp@::Reflector".
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first). */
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

const int kReflectorType = 0x1B;

class Reflector : public Weapon::WeaponLaserBase {
  public:
    Reflector(const boost::weak_ptr<CharInfo> &owner, const UnkWeaponModelDesc_8006465C *modelDesc);
    virtual ~Reflector();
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
CHECK_SIZEOF(Reflector, 0x48);

const char *Reflector::s_name = "Reflector";

const UnkWeaponModelSubPart_80063828 s_subParts[1] = {
    {0x6B, 0, 0},
};

const UnkWeaponModelPart_8006465C s_weaponParts[3] = {
    {-1, 0x2328, 0x14, -1, 0, 0},
    {0x238C, -1, 0x15, -1, 0, 0},
    {0x251C, -1, 0x16, 0x5C, s_subParts, 1},
};

const int s_weaponNumbers[1] = {0x2329};

const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 3, s_weaponNumbers, 1};

const UnkWeaponModelPart_8006465C s_itemParts[3] = {
    {-1, 0x801, 0x14, -1, 0, 0},
    {0x238C, -1, 0x15, -1, 0, 0},
    {0x251C, -1, 0x16, 0x5C, s_subParts, 1},
};

const int s_itemNumbers[2] = {0x2328, 0x801};

const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 3, s_itemNumbers, 2};

Reflector::Reflector(const boost::weak_ptr<CharInfo> &owner,
                     const UnkWeaponModelDesc_8006465C *modelDesc)
    : Weapon::WeaponLaserBase(owner, kReflectorType) {
    field_0x18 = 6;
    field_0x1C = new UnkWeaponModel_800631FC(owner, modelDesc);
}

Reflector::~Reflector() {
    delete field_0x1C;
}

/* fn_8005CFF0 and Update require a non-null field_0x1C (successful model allocation in the
 * constructor); fn_8005CFF0 also requires non-null position and rotation inputs (forwarded to
 * WeaponBase::fn_8005CFF0 and fn_800632E8). */
void Reflector::fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    Weapon::WeaponBase::fn_8005CFF0(position, rotation);
    fn_800632E8(field_0x1C, position, rotation);
}

void Reflector::Update(float dt) {
    Weapon::WeaponGunBase::Update(dt);
    fn_800632A0(field_0x1C, dt);
}

/* Shoot, ShootAt, Fire, and PlayShotEffects require a non-null field_0x1C with usable frame 0
 * storage (fn_80063234(field_0x1C, 0)), a live sound manager from
 * UnkSoundManagerSingleton_80053164::Instance() (passed directly to fn_801D53C4), and valid
 * borrowed time-scale float storage from fn_8005E418(m_owner) for as long as the created effect
 * updates (a live m_owner requires readable storage at field_0x60 + 1; an expired m_owner falls
 * back to global storage at lbl_8057D6A0.field_0xC.field_0x10). */
float Reflector::Shoot(const Fn8040Vector3 &arg) {
    UnkParams_80051D10 params = fn_80069424(this, fn_80063234(field_0x1C, 0), arg);
    params.field_0x38 = field_0x3C;
    return Fire(params);
}

float Reflector::ShootAt(const Fn8040Vector3 &arg, const Fn8040Vector3 &target) {
    UnkParams_80051D10 params = fn_80069298(this, fn_80063234(field_0x1C, 0), arg, target);
    params.field_0x38 = field_0x3C;
    return Fire(params);
}

float Reflector::Fire(const UnkParams_80051D10 &params) {
    fn_80051C34(kReflectorType, params);
    PlayShotEffects();
    fn_8005EB94(1);
    return -1.0f;
}

void Reflector::PlayShotEffects() {
    /* Matching workaround: named matrix local matches the original's mr r0, r3 / mr r4, r0 before
     * fn_8040FB08 (same pattern as WeaponSpecialOmochaoGun.cpp). Revisit when another form with
     * the same code is found. */
    Fn8040Matrix34 *matrix = fn_80063234(field_0x1C, 0);
    Fn8040Vector3 position = fn_8040FB08(matrix);
    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x202A, &position, 0, 1, 0, 0);
    fn_8005E418(fn_80063234(field_0x1C, 0), 0x1A2, m_owner);
}

} // namespace

extern "C" void fn_80225390(void) {
    std::printf("%s::Initialize\n", Reflector::s_name);
    fn_8006B50C(0x5C, 0);
    fn_8006B50C(0x14, 0);
    fn_8006B50C(0x15, 0);
    fn_8006B50C(0x16, 0);
    fn_8006B50C(0x6B, 0);
    fn_80051CC8(kReflectorType);
    fn_8005B760(kReflectorType);
}

extern "C" void fn_80225358(void) {
    std::printf("%s::Finalize\n", Reflector::s_name);
    fn_80051C80(kReflectorType);
}

namespace {

Weapon::WeaponBase *Reflector::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new Reflector(owner, &s_weaponModel);
}

Weapon::Item *Reflector::CreateItem() {
    return new Weapon::Item(&s_itemModel);
}

} // namespace

GadgetTypeInfo g_reflectorGadgetTypeInfo = {
    Reflector::s_name, fn_80225390, fn_80225358, 0, 0, 0x80, 0x00F3, 4, 0, 0, 0,
};

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the startup-initialized 1.0f and
 * 5.0f fields in g_reflectorDescription (same pattern as WeaponSpecialOmochaoGun.cpp). Revisit
 * when the original initializer is found. */
UnkWeaponDescription_8005B9D4 g_reflectorDescription = {
    Reflector::s_name,
    Reflector::Create,
    Reflector::CreateItem,
    0,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    20,
    3,
    0x2003,
    0.5f,
    0.4f,
    0.0f,
};
