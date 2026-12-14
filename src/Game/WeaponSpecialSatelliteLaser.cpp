/* WeaponSpecialSatelliteLaser::SatelliteLaser (class and namespace names from RTTI, with
 * Weapon::WeaponLockonBase as its direct base). File name inferred from namespace. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/DebugDisp.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWeaponModel_800631FC.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponLockonBase.h"
#include "Game/fn_8006_resource_list.h"
#include "Game/fn_80275AC4.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace WeaponSpecialSatelliteLaser {

const int kSatelliteLaser01Type = 0x3B;
const int kSatelliteLaser02Type = 0x3C;

UnkDebugColor_802E0E84 s_lockonColor(0xAF, 0x00, 0xFF, 0x32);

class SatelliteLaser : public Weapon::WeaponLockonBase {
  public:
    SatelliteLaser(const boost::weak_ptr<CharInfo> &owner, int lockonType, int weaponType);
    virtual ~SatelliteLaser();
    virtual void fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation);
    virtual void Update(float dt);
    virtual void fn_80276BB4();
    virtual float fn_80276BE4(const boost::shared_ptr<Weapon::LockonTarget> &target,
                              int frameIndex);

    static Weapon::WeaponBase *Create01(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItem01();
    static Weapon::WeaponBase *Create02(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItem02();

    static float s_fireInterval;
    static const char *s_name01;
    static const char *s_name02;
};
CHECK_SIZEOF(SatelliteLaser, 0x3C);

float SatelliteLaser::s_fireInterval = 0.25f;

const UnkWeaponModelPart_8006465C s_weaponParts[2] = {
    {-1, 0x2328, 0x4D, -1, 0, 0},
    {0x233C, -1, 0x4E, -1, 0, 0},
};

const int s_weaponNumbers[2] = {0x2329, 0x2329};

const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 2, s_weaponNumbers, 2};

const UnkWeaponModelPart_8006465C s_itemParts[2] = {
    {-1, 0x801, 0x4D, -1, 0, 0},
    {0x233C, -1, 0x4E, -1, 0, 0},
};

const int s_itemNumbers[2] = {0x2328, 0x801};

const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 2, s_itemNumbers, 2};

const char *SatelliteLaser::s_name01 = "SatelliteLaser01";
const char *SatelliteLaser::s_name02 = "SatelliteLaser02";

inline SatelliteLaser::SatelliteLaser(const boost::weak_ptr<CharInfo> &owner, int lockonType,
                                      int weaponType)
    : Weapon::WeaponLockonBase(owner, lockonType, weaponType) {
    field_0x1C = new UnkWeaponModel_800631FC(owner, &s_weaponModel);
    fn_8005F830(s_lockonColor);
}

SatelliteLaser::~SatelliteLaser() {
    delete field_0x1C;
}

/* fn_8005CFF0, Update, and fn_80276BE4 require non-null field_0x1C (successful model allocation
 * in the constructor) and usable model frame storage (frame 1 in Update; in fn_80276BE4, a
 * nonnegative frameIndex and usable storage for that frame, including frame 0 when fn_80063234
 * falls back to it). */
void SatelliteLaser::fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    Weapon::WeaponBase::fn_8005CFF0(position, rotation);
    fn_800632E8(field_0x1C, position, rotation);
}

void SatelliteLaser::Update(float dt) {
    Weapon::WeaponLockonBase::fn_8005FAF0(dt);
    fn_800632A0(field_0x1C, dt);
    fn_8005F854(fn_80063234(field_0x1C, 1), fn_80051AC8(field_0x14));
    fn_8005FACC(dt);
}

float SatelliteLaser::fn_80276BE4(const boost::shared_ptr<Weapon::LockonTarget> &target,
                                  int frameIndex) {
    if (fn_8005F9C8() > 0) {
        fn_80051C34(field_0x14, fn_800690E4(this, fn_80063234(field_0x1C, frameIndex), target));
        fn_8005F878(1);
    }
    return s_fireInterval;
}

void SatelliteLaser::fn_80276BB4() {
    fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x2020, 0, 0);
}

} // namespace WeaponSpecialSatelliteLaser

extern "C" void fn_80276B60(void) {
    fn_8006B50C(0x4D, 0);
    fn_8006B50C(0x4E, 0);
    fn_80051CC8(WeaponSpecialSatelliteLaser::kSatelliteLaser01Type);
    fn_80051CC8(WeaponSpecialSatelliteLaser::kSatelliteLaser02Type);
    fn_8005B760(WeaponSpecialSatelliteLaser::kSatelliteLaser01Type);
    fn_8005B760(WeaponSpecialSatelliteLaser::kSatelliteLaser02Type);
}

extern "C" void fn_80276B34(void) {
    fn_80051C80(WeaponSpecialSatelliteLaser::kSatelliteLaser01Type);
    fn_80051C80(WeaponSpecialSatelliteLaser::kSatelliteLaser02Type);
}

namespace WeaponSpecialSatelliteLaser {

Weapon::WeaponBase *SatelliteLaser::Create01(const boost::weak_ptr<CharInfo> &owner) {
    return new SatelliteLaser(owner, 1, kSatelliteLaser01Type);
}

Weapon::Item *SatelliteLaser::CreateItem01() {
    return new Weapon::Item(&s_itemModel);
}

Weapon::WeaponBase *SatelliteLaser::Create02(const boost::weak_ptr<CharInfo> &owner) {
    return new SatelliteLaser(owner, 2, kSatelliteLaser02Type);
}

Weapon::Item *SatelliteLaser::CreateItem02() {
    return new Weapon::Item(&s_itemModel);
}

} // namespace WeaponSpecialSatelliteLaser

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the startup-initialized 1.0f and
 * 5.0f fields in both descriptions (same pattern as WeaponSpecialShadowRifle.cpp). Revisit when
 * the original initializer is found. */
UnkWeaponDescription_8005B9D4 lbl_8054D460 = {
    WeaponSpecialSatelliteLaser::SatelliteLaser::s_name01,
    WeaponSpecialSatelliteLaser::SatelliteLaser::Create01,
    WeaponSpecialSatelliteLaser::SatelliteLaser::CreateItem01,
    0,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    6,
    1,
    0x2002,
    0.0f,
    0.0f,
    0.0f,
};

UnkWeaponDescription_8005B9D4 lbl_8054D490 = {
    WeaponSpecialSatelliteLaser::SatelliteLaser::s_name02,
    WeaponSpecialSatelliteLaser::SatelliteLaser::Create02,
    WeaponSpecialSatelliteLaser::SatelliteLaser::CreateItem02,
    0,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    10,
    1,
    0x2002,
    0.0f,
    0.0f,
    0.0f,
};
