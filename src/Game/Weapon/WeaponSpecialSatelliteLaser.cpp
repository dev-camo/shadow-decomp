/* WeaponSpecialSatelliteLaser::SatelliteLaser (class and namespace names from RTTI, with
 * Weapon::WeaponLockonBase as its direct base). File name inferred from namespace. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Math/ColorARGB.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Weapon/WeaponFile.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Weapon/WeaponItem.h"
#include "Game/Weapon/WeaponLockonBase.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Weapon/WeaponSpecial.h"
#include "Game/Weapon/WeaponUtility.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace WeaponSpecialSatelliteLaser {

static const ColorARGB s_lockonColor(0xAF, 0x00, 0xFF, 0x32);

class SatelliteLaser : public Weapon::WeaponLockonBase {
  public:
    /* The parameters are those of the North American Xbox release (0x26CA30). */
    SatelliteLaser(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id kind, int maxTargets,
                   const WeaponModelDesc *modelDesc);
    virtual ~SatelliteLaser();
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    virtual void Update(float dt);
    virtual void OnLockon();
    virtual float OnFire(const boost::shared_ptr<Weapon::LockonTarget> &target, int shotIndex);

    static Weapon::WeaponBase *Create01(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItem01();
    static Weapon::WeaponBase *Create02(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItem02();

    static float s_fireInterval;
    static const char *s_name01;
    static const char *s_name02;
};
CHECK_SIZEOF_GC(SatelliteLaser, 0x3C);
CHECK_SIZEOF_PS2(SatelliteLaser, 0x50);

float SatelliteLaser::s_fireInterval = 0.25f;

const WeaponModelPartDesc s_weaponParts[2] = {
    {-1, 0x2328, WeaponFile::SPCLLASERGUN_DFF, -1, 0, 0},
    {0x233C, -1, WeaponFile::SPCLLASERGUN_EFF_DFF, -1, 0, 0},
};

const int s_weaponNodeIds[2] = {0x2329, 0x2329};

const WeaponModelDesc s_weaponModel = {s_weaponParts, 2, s_weaponNodeIds, 2};

const WeaponModelPartDesc s_itemParts[2] = {
    {-1, 0x801, WeaponFile::SPCLLASERGUN_DFF, -1, 0, 0},
    {0x233C, -1, WeaponFile::SPCLLASERGUN_EFF_DFF, -1, 0, 0},
};

const int s_itemNodeIds[2] = {0x2328, 0x801};

const WeaponModelDesc s_itemModel = {s_itemParts, 2, s_itemNodeIds, 2};

inline SatelliteLaser::SatelliteLaser(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id kind,
                                      int maxTargets, const WeaponModelDesc *modelDesc)
    : Weapon::WeaponLockonBase(owner, maxTargets, kind) {
    m_model = new WeaponModel(owner, modelDesc);
    SetDebugColor(s_lockonColor);
}

SatelliteLaser::~SatelliteLaser() {
    delete m_model;
}

void SatelliteLaser::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    Weapon::WeaponBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
}

void SatelliteLaser::Update(float dt) {
    Weapon::WeaponLockonBase::UpdateLockon(dt);
    m_model->Update(dt);
    SetSearchRay(m_model->GetFrameMatrix(1), Weapon::Bullet::GetRange(m_kind));
    TickLockon(dt);
}

float SatelliteLaser::OnFire(const boost::shared_ptr<Weapon::LockonTarget> &target, int shotIndex) {
    if (GetTargetCount() > 0) {
        Weapon::Bullet::Create(
            m_kind, Weapon::MakeBulletParam(this, m_model->GetFrameMatrix(shotIndex), target));
        AddFiredCount(1);
    }
    return s_fireInterval;
}

void SatelliteLaser::OnLockon() {
    AudioManager::Instance()->Play(SE_WV32_BKLOCKON, 0, 0);
}

void Initialize() {
    RequestResourceByIndex(WeaponFile::SPCLLASERGUN_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::SPCLLASERGUN_EFF_DFF, REQUEST_FILE);
    Weapon::Bullet::Initialize(Weapon::Kind::SatelliteLaser01);
    Weapon::Bullet::Initialize(Weapon::Kind::SatelliteLaser02);
    Weapon::SetAvailable(Weapon::Kind::SatelliteLaser01);
    Weapon::SetAvailable(Weapon::Kind::SatelliteLaser02);
}

void Finalize() {
    Weapon::Bullet::Finalize(Weapon::Kind::SatelliteLaser01);
    Weapon::Bullet::Finalize(Weapon::Kind::SatelliteLaser02);
}

const char *SatelliteLaser::s_name01 = "SatelliteLaser01";

Weapon::WeaponBase *SatelliteLaser::Create01(const boost::weak_ptr<CharInfo> &owner) {
    return new SatelliteLaser(owner, Weapon::Kind::SatelliteLaser01, 1, &s_weaponModel);
}

Weapon::Item *SatelliteLaser::CreateItem01() {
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
    SE_WV02_GETWEAPON3,
    0.0f,
    0.0f,
    0.0f,
};

namespace WeaponSpecialSatelliteLaser {

const char *SatelliteLaser::s_name02 = "SatelliteLaser02";

Weapon::WeaponBase *SatelliteLaser::Create02(const boost::weak_ptr<CharInfo> &owner) {
    return new SatelliteLaser(owner, Weapon::Kind::SatelliteLaser02, 2, &s_weaponModel);
}

Weapon::Item *SatelliteLaser::CreateItem02() {
    return new Weapon::Item(&s_itemModel);
}

} // namespace WeaponSpecialSatelliteLaser

Weapon::Description g_satelliteLaser02Description = {
    WeaponSpecialSatelliteLaser::SatelliteLaser::s_name02,
    WeaponSpecialSatelliteLaser::SatelliteLaser::Create02,
    WeaponSpecialSatelliteLaser::SatelliteLaser::CreateItem02,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    10,
    1,
    SE_WV02_GETWEAPON3,
    0.0f,
    0.0f,
    0.0f,
};
