/* WeaponSpecialSatelliteLaser::SatelliteLaser (class and namespace names from RTTI, with
 * Weapon::WeaponLockonBase as its direct base). File name inferred from namespace. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/ColorARGB.h"
#include "Game/MetersToUnits.h"
#include "Game/Bullet.h"
#include "Game/AudioManager.h"
#include "Game/WeaponModel.h"
#include "Game/Weapon.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponLockonBase.h"
#include "Game/ResourceRequest.h"
#include "Game/WeaponSpecial.h"
#include "Game/WeaponUtility.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace WeaponSpecialSatelliteLaser {

ColorARGB s_lockonColor(0xAF, 0x00, 0xFF, 0x32);

class SatelliteLaser : public Weapon::WeaponLockonBase {
  public:
    SatelliteLaser(const boost::weak_ptr<CharInfo> &owner, int maxTargets, Weapon::Kind::Id kind);
    virtual ~SatelliteLaser();
    virtual void fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation);
    virtual void Update(float dt);
    virtual void OnLockon();
    virtual float OnFire(const boost::shared_ptr<Weapon::LockonTarget> &target, int frameIndex);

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

const WeaponModelPartDesc s_weaponParts[2] = {
    {-1, 0x2328, 0x4D, -1, 0, 0},
    {0x233C, -1, 0x4E, -1, 0, 0},
};

const int s_weaponNodeIds[2] = {0x2329, 0x2329};

const WeaponModelDesc s_weaponModel = {s_weaponParts, 2, s_weaponNodeIds, 2};

const WeaponModelPartDesc s_itemParts[2] = {
    {-1, 0x801, 0x4D, -1, 0, 0},
    {0x233C, -1, 0x4E, -1, 0, 0},
};

const int s_itemNodeIds[2] = {0x2328, 0x801};

const WeaponModelDesc s_itemModel = {s_itemParts, 2, s_itemNodeIds, 2};

const char *SatelliteLaser::s_name01 = "SatelliteLaser01";
const char *SatelliteLaser::s_name02 = "SatelliteLaser02";

inline SatelliteLaser::SatelliteLaser(const boost::weak_ptr<CharInfo> &owner, int maxTargets,
                                      Weapon::Kind::Id kind)
    : Weapon::WeaponLockonBase(owner, maxTargets, kind) {
    field_0x1C = new WeaponModel(owner, &s_weaponModel);
    SetDebugColor(s_lockonColor);
}

SatelliteLaser::~SatelliteLaser() {
    delete field_0x1C;
}

/* fn_8005CFF0, Update, and OnFire require non-null field_0x1C (successful model allocation in
 * the constructor) and usable model frame storage (frame 1 in Update; in OnFire, a nonnegative
 * frameIndex and usable storage for that frame, including frame 0 when WeaponModel::GetFrameMatrix
 * falls back to it). */
void SatelliteLaser::fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation) {
    Weapon::WeaponBase::fn_8005CFF0(position, rotation);
    field_0x1C->SetTransform(position, rotation);
}

void SatelliteLaser::Update(float dt) {
    Weapon::WeaponLockonBase::UpdateLockon(dt);
    field_0x1C->Update(dt);
    SetSearchRay(field_0x1C->GetFrameMatrix(1), Weapon::Bullet::GetRange(m_kind));
    TickLockon(dt);
}

float SatelliteLaser::OnFire(const boost::shared_ptr<Weapon::LockonTarget> &target,
                             int frameIndex) {
    if (GetTargetCount() > 0) {
        Weapon::Bullet::Create(
            m_kind, Weapon::MakeBulletParam(this, field_0x1C->GetFrameMatrix(frameIndex), target));
        AddFiredCount(1);
    }
    return s_fireInterval;
}

void SatelliteLaser::OnLockon() {
    AudioManager::Instance()->Play(0x2020, 0, 0);
}

void Initialize() {
    RequestResourceByIndex(0x4D, REQUEST_FILE);
    RequestResourceByIndex(0x4E, REQUEST_FILE);
    Weapon::Bullet::Initialize(Weapon::Kind::SatelliteLaser01);
    Weapon::Bullet::Initialize(Weapon::Kind::SatelliteLaser02);
    Weapon::SetAvailable(Weapon::Kind::SatelliteLaser01);
    Weapon::SetAvailable(Weapon::Kind::SatelliteLaser02);
}

void Finalize() {
    Weapon::Bullet::Finalize(Weapon::Kind::SatelliteLaser01);
    Weapon::Bullet::Finalize(Weapon::Kind::SatelliteLaser02);
}

Weapon::WeaponBase *SatelliteLaser::Create01(const boost::weak_ptr<CharInfo> &owner) {
    return new SatelliteLaser(owner, 1, Weapon::Kind::SatelliteLaser01);
}

Weapon::Item *SatelliteLaser::CreateItem01() {
    return new Weapon::Item(&s_itemModel);
}

Weapon::WeaponBase *SatelliteLaser::Create02(const boost::weak_ptr<CharInfo> &owner) {
    return new SatelliteLaser(owner, 2, Weapon::Kind::SatelliteLaser02);
}

Weapon::Item *SatelliteLaser::CreateItem02() {
    return new Weapon::Item(&s_itemModel);
}

} // namespace WeaponSpecialSatelliteLaser

Weapon::Description g_satelliteLaser01Description = {
    WeaponSpecialSatelliteLaser::SatelliteLaser::s_name01,
    WeaponSpecialSatelliteLaser::SatelliteLaser::Create01,
    WeaponSpecialSatelliteLaser::SatelliteLaser::CreateItem01,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    6,
    1,
    0x2002,
    0.0f,
    0.0f,
    0.0f,
};

Weapon::Description g_satelliteLaser02Description = {
    WeaponSpecialSatelliteLaser::SatelliteLaser::s_name02,
    WeaponSpecialSatelliteLaser::SatelliteLaser::Create02,
    WeaponSpecialSatelliteLaser::SatelliteLaser::CreateItem02,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    10,
    1,
    0x2002,
    0.0f,
    0.0f,
    0.0f,
};
