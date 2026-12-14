/* OmochaoGun (class name from RTTI, with Weapon::WeaponLaserBase as its direct base). The file
 * name and unnamed namespace come from the RTTI name
 * "@unnamed@WeaponSpecialOmochaoGun_cpp@::OmochaoGun". Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/EffectElement.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWeaponModel_800631FC.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponLaserBase.h"
#include "Game/fn_8005E418.h"
#include "Game/fn_8006_resource_list.h"
#include "Game/fn_80275AC4.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace {

const int kOmochaoGun01Type = 0x3F;
const int kOmochaoGun02Type = 0x40;

class OmochaoGun : public Weapon::WeaponLaserBase {
  public:
    OmochaoGun(const boost::weak_ptr<CharInfo> &owner, int weaponType,
               const UnkWeaponModelDesc_8006465C *modelDesc);
    virtual ~OmochaoGun();
    virtual void fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation);
    virtual void Update(float dt);
    virtual void fn_8005CF64();
    virtual void fn_8005CF38();
    virtual float Shoot(const Fn8040Vector3 &arg);
    virtual float ShootAt(const Fn8040Vector3 &arg, const Fn8040Vector3 &target);

    void RefreshEffect();
    float Fire(const UnkParams_80051D10 &params);
    void PlayShotSound();

    static Weapon::WeaponBase *Create01(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItem01();
    static Weapon::WeaponBase *Create02(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItem02();

    static const char *s_name01;
    static const char *s_name02;

    /* 0x48 */ bool field_0x48;
    /* 0x4C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
};
CHECK_SIZEOF(OmochaoGun, 0x54);

const UnkWeaponModelPart_8006465C s_weaponParts[1] = {
    {-1, 0x2328, 0x4F, -1, 0, 0},
};

const int s_weaponNumbers[1] = {0x2329};

const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 1, s_weaponNumbers, 1};

const UnkWeaponModelPart_8006465C s_itemParts[1] = {
    {-1, 0x801, 0x4F, -1, 0, 0},
};

const int s_itemNumbers[2] = {0x2328, 0x801};

const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 1, s_itemNumbers, 2};

const char *OmochaoGun::s_name01 = "OmochaoGun01";
const char *OmochaoGun::s_name02 = "OmochaoGun02";

/* Calls RefreshEffect immediately after allocating field_0x1C; requires successful model
 * allocation (field_0x1C != 0) and usable frame 0 storage (fn_80063234(field_0x1C, 0)). */
OmochaoGun::OmochaoGun(const boost::weak_ptr<CharInfo> &owner, int weaponType,
                       const UnkWeaponModelDesc_8006465C *modelDesc)
    : Weapon::WeaponLaserBase(owner, weaponType) {
    field_0x18 = 6;
    field_0x48 = false;
    field_0x1C = new UnkWeaponModel_800631FC(owner, modelDesc);
    RefreshEffect();
}

/* Destructor, Update, and RefreshEffect each test !m_effect.expired() before dereferencing
 * m_effect.lock(), requiring a non-expired m_effect to lock to a non-null EffectElement. */
OmochaoGun::~OmochaoGun() {
    if (!m_effect.expired()) {
        m_effect.lock()->ClearFlags(Effect::System::ELEMENT_ACTIVE);
    }
    if (field_0x1C != 0) {
        delete field_0x1C;
    }
}

void OmochaoGun::fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    Weapon::WeaponBase::fn_8005CFF0(position, rotation);
    if (field_0x1C != 0) {
        fn_800632E8(field_0x1C, position, rotation);
    }
}

void OmochaoGun::Update(float dt) {
    Weapon::WeaponGunBase::Update(dt);
    if (field_0x1C != 0) {
        fn_800632A0(field_0x1C, dt);
    }
    if (field_0x38 > 0) {
        RefreshEffect();
    }
    if (!m_effect.expired()) {
        if (field_0x48) {
            m_effect.lock()->SetFlags(Effect::System::ELEMENT_FLAG_8);
        } else {
            m_effect.lock()->ClearFlags(Effect::System::ELEMENT_FLAG_8);
        }
    }
}

void OmochaoGun::fn_8005CF64() {
    if (field_0x1C != 0) {
        fn_80063130(field_0x1C);
    }
    field_0x48 = false;
}

void OmochaoGun::fn_8005CF38() {
    if (field_0x1C != 0) {
        fn_80063154(field_0x1C);
    }
    field_0x48 = true;
}

/* Shoot, ShootAt, RefreshEffect, and PlayShotSound require non-null field_0x1C (successful model
 * allocation in the constructor) and usable frame 0 storage (PlayShotSound also dereferences the
 * frame 0 pointer via fn_8040FB08). */
float OmochaoGun::Shoot(const Fn8040Vector3 &arg) {
    UnkParams_80051D10 params = fn_80069424(this, fn_80063234(field_0x1C, 0), arg);
    params.field_0x38 = field_0x3C;
    return Fire(params);
}

float OmochaoGun::ShootAt(const Fn8040Vector3 &arg, const Fn8040Vector3 &target) {
    UnkParams_80051D10 params = fn_80069298(this, fn_80063234(field_0x1C, 0), arg, target);
    params.field_0x38 = field_0x3C;
    return Fire(params);
}

void OmochaoGun::RefreshEffect() {
    if (!m_effect.expired()) {
        m_effect.lock()->ClearFlags(Effect::System::ELEMENT_ACTIVE);
    }
    m_effect = fn_8005E468(fn_80063234(field_0x1C, 0), 0x1DF, m_owner);
}

float OmochaoGun::Fire(const UnkParams_80051D10 &params) {
    fn_80051C34(field_0x14, params);
    PlayShotSound();
    fn_8005EB94(1);
    return -1.0f;
}

void OmochaoGun::PlayShotSound() {
    /* Matching workaround: named matrix local matches the original's mr r0, r3 / mr r4, r0 before
     * fn_8040FB08 (same pattern as WeaponSpecialShadowRifle.cpp). Revisit when another form with
     * the same code is found. */
    Fn8040Matrix34 *matrix = fn_80063234(field_0x1C, 0);
    Fn8040Vector3 position = fn_8040FB08(matrix);
    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0xE029, &position, 0, 1);
}

} // namespace

extern "C" void fn_802763B0(void) {
    fn_8006B50C(0x4F, 0);
    fn_80051CC8(kOmochaoGun01Type);
    fn_80051CC8(kOmochaoGun02Type);
    fn_8005B760(kOmochaoGun01Type);
    fn_8005B760(kOmochaoGun02Type);
}

extern "C" void fn_802763AC(void) {}

namespace {

Weapon::WeaponBase *OmochaoGun::Create01(const boost::weak_ptr<CharInfo> &owner) {
    return new OmochaoGun(owner, kOmochaoGun01Type, &s_weaponModel);
}

Weapon::Item *OmochaoGun::CreateItem01() {
    return new Weapon::Item(&s_itemModel);
}

Weapon::WeaponBase *OmochaoGun::Create02(const boost::weak_ptr<CharInfo> &owner) {
    return new OmochaoGun(owner, kOmochaoGun02Type, &s_weaponModel);
}

Weapon::Item *OmochaoGun::CreateItem02() {
    return new Weapon::Item(&s_itemModel);
}

} // namespace

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the startup-initialized 1.0f and
 * 5.0f fields in both descriptions (same pattern as WeaponSpecialShadowRifle.cpp). Revisit when
 * the original initializer is found. */
UnkWeaponDescription_8005B9D4 lbl_8054D380 = {
    OmochaoGun::s_name01,
    OmochaoGun::Create01,
    OmochaoGun::CreateItem01,
    0,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    10,
    1,
    0x2002,
    1.0f,
    0.5f,
    0.0f,
};

UnkWeaponDescription_8005B9D4 lbl_8054D3B0 = {
    OmochaoGun::s_name02,
    OmochaoGun::Create02,
    OmochaoGun::CreateItem02,
    0,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    20,
    1,
    0x2002,
    1.0f,
    0.5f,
    0.0f,
};
