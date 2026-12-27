/* OmochaoGun (class name from RTTI, with Weapon::WeaponLaserBase as its direct base). The file
 * name and unnamed namespace come from the RTTI name
 * "@unnamed@WeaponSpecialOmochaoGun_cpp@::OmochaoGun". Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/EffectElement.h"
#include "Game/MetersToUnits.h"
#include "Game/Bullet.h"
#include "Game/AudioManager.h"
#include "Game/WeaponModel.h"
#include "Game/Weapon.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponLaserBase.h"
#include "Game/WeaponEffect.h"
#include "Game/ResourceRequest.h"
#include "Game/WeaponSpecial.h"
#include "Game/WeaponUtility.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace {

class OmochaoGun : public Weapon::WeaponLaserBase {
  public:
    OmochaoGun(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id kind,
               const WeaponModelDesc *modelDesc);
    virtual ~OmochaoGun();
    virtual void fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation);
    virtual void Update(float dt);
    virtual void fn_8005CF64();
    virtual void fn_8005CF38();
    virtual float Shoot(const Vector3 &arg);
    virtual float ShootAt(const Vector3 &arg, const Vector3 &target);

    void RefreshEffect();
    float Fire(const Weapon::Bullet::BulletParam &params);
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

const WeaponModelPartDesc s_weaponParts[1] = {
    {-1, 0x2328, 0x4F, -1, 0, 0},
};

const int s_weaponNodeIds[1] = {0x2329};

const WeaponModelDesc s_weaponModel = {s_weaponParts, 1, s_weaponNodeIds, 1};

const WeaponModelPartDesc s_itemParts[1] = {
    {-1, 0x801, 0x4F, -1, 0, 0},
};

const int s_itemNodeIds[2] = {0x2328, 0x801};

const WeaponModelDesc s_itemModel = {s_itemParts, 1, s_itemNodeIds, 2};

const char *OmochaoGun::s_name01 = "OmochaoGun01";
const char *OmochaoGun::s_name02 = "OmochaoGun02";

/* Calls RefreshEffect immediately after allocating field_0x1C; requires successful model
 * allocation (field_0x1C != 0) and usable frame 0 storage (field_0x1C->GetFrameMatrix(0)). */
OmochaoGun::OmochaoGun(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id kind,
                       const WeaponModelDesc *modelDesc)
    : Weapon::WeaponLaserBase(owner, kind) {
    m_type = Weapon::Type::Laser;
    field_0x48 = false;
    field_0x1C = new WeaponModel(owner, modelDesc);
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

void OmochaoGun::fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation) {
    Weapon::WeaponBase::fn_8005CFF0(position, rotation);
    if (field_0x1C != 0) {
        field_0x1C->SetTransform(position, rotation);
    }
}

void OmochaoGun::Update(float dt) {
    Weapon::WeaponGunBase::Update(dt);
    if (field_0x1C != 0) {
        field_0x1C->Update(dt);
    }
    if (field_0x38 > 0) {
        RefreshEffect();
    }
    if (!m_effect.expired()) {
        if (field_0x48) {
            m_effect.lock()->SetFlags(Effect::System::ELEMENT_HIDDEN);
        } else {
            m_effect.lock()->ClearFlags(Effect::System::ELEMENT_HIDDEN);
        }
    }
}

void OmochaoGun::fn_8005CF64() {
    if (field_0x1C != 0) {
        field_0x1C->Show();
    }
    field_0x48 = false;
}

void OmochaoGun::fn_8005CF38() {
    if (field_0x1C != 0) {
        field_0x1C->Hide();
    }
    field_0x48 = true;
}

/* Shoot, ShootAt, RefreshEffect, and PlayShotSound require non-null field_0x1C (successful model
 * allocation in the constructor) and usable frame 0 storage (PlayShotSound also dereferences the
 * frame 0 pointer via GetTranslation). */
float OmochaoGun::Shoot(const Vector3 &arg) {
    Weapon::Bullet::BulletParam params =
        Weapon::MakeBulletParam(this, field_0x1C->GetFrameMatrix(0), arg);
    params.m_reflectCallback = field_0x3C;
    return Fire(params);
}

float OmochaoGun::ShootAt(const Vector3 &arg, const Vector3 &target) {
    Weapon::Bullet::BulletParam params =
        Weapon::MakeBulletParam(this, field_0x1C->GetFrameMatrix(0), arg, target);
    params.m_reflectCallback = field_0x3C;
    return Fire(params);
}

void OmochaoGun::RefreshEffect() {
    if (!m_effect.expired()) {
        m_effect.lock()->ClearFlags(Effect::System::ELEMENT_ACTIVE);
    }
    m_effect = Weapon::PlayEffectFollowing(field_0x1C->GetFrameMatrix(0), 0x1DF, m_owner);
}

float OmochaoGun::Fire(const Weapon::Bullet::BulletParam &params) {
    Weapon::Bullet::Create(m_kind, params);
    PlayShotSound();
    fn_8005EB94(1);
    return -1.0f;
}

void OmochaoGun::PlayShotSound() {
    Matrix34 *matrix = field_0x1C->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);
    AudioManager::Instance()->Play(0xE029, &position, 0, SE_OPTION_POSITION);
}

} // namespace

namespace WeaponSpecialOmochaoGun {

void Initialize() {
    RequestResourceByIndex(0x4F, REQUEST_FILE);
    Weapon::Bullet::Initialize(Weapon::Kind::OmochaoGun01);
    Weapon::Bullet::Initialize(Weapon::Kind::OmochaoGun02);
    Weapon::SetAvailable(Weapon::Kind::OmochaoGun01);
    Weapon::SetAvailable(Weapon::Kind::OmochaoGun02);
}

void Finalize() {}

} // namespace WeaponSpecialOmochaoGun

namespace {

Weapon::WeaponBase *OmochaoGun::Create01(const boost::weak_ptr<CharInfo> &owner) {
    return new OmochaoGun(owner, Weapon::Kind::OmochaoGun01, &s_weaponModel);
}

Weapon::Item *OmochaoGun::CreateItem01() {
    return new Weapon::Item(&s_itemModel);
}

Weapon::WeaponBase *OmochaoGun::Create02(const boost::weak_ptr<CharInfo> &owner) {
    return new OmochaoGun(owner, Weapon::Kind::OmochaoGun02, &s_weaponModel);
}

Weapon::Item *OmochaoGun::CreateItem02() {
    return new Weapon::Item(&s_itemModel);
}

} // namespace

Weapon::Description g_omochaoGun01Description = {
    OmochaoGun::s_name01,
    OmochaoGun::Create01,
    OmochaoGun::CreateItem01,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    10,
    1,
    0x2002,
    1.0f,
    0.5f,
    0.0f,
};

Weapon::Description g_omochaoGun02Description = {
    OmochaoGun::s_name02,
    OmochaoGun::Create02,
    OmochaoGun::CreateItem02,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    20,
    1,
    0x2002,
    1.0f,
    0.5f,
    0.0f,
};
