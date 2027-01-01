/* OmochaoGun (class name from RTTI, with Weapon::WeaponLaserBase as its direct base). The file
 * name and unnamed namespace come from the RTTI name
 * "@unnamed@WeaponSpecialOmochaoGun_cpp@::OmochaoGun". Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Effect/EffectElement.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Weapon/WeaponFile.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Weapon/WeaponItem.h"
#include "Game/Weapon/WeaponLaserBase.h"
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Weapon/WeaponSpecial.h"
#include "Game/Weapon/WeaponUtility.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace {

class OmochaoGun : public Weapon::WeaponLaserBase {
  public:
    OmochaoGun(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id kind,
               const WeaponModelDesc *modelDesc);
    virtual ~OmochaoGun();
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    virtual void Update(float dt);
    virtual void Show();
    virtual void Hide();
    virtual float Shoot(const Vector3 &shooterVelocity);
    virtual float Shoot(const Vector3 &shooterVelocity, const Vector3 &target);

    void RefreshEffect();
    float Fire(const Weapon::Bullet::BulletParam &params);
    void PlayShotSound();

    static Weapon::WeaponBase *Create01(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItem01();
    static Weapon::WeaponBase *Create02(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItem02();

    static const char *s_name01;
    static const char *s_name02;

    /* 0x48 */ bool m_hidden;
    /* 0x4C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
};
CHECK_SIZEOF_GC(OmochaoGun, 0x54);
CHECK_SIZEOF_PS2(OmochaoGun, 0x70);

const WeaponModelPartDesc s_weaponParts[1] = {
    {-1, 0x2328, WeaponFile::SPCLOMOCHAOGUN_DFF, -1, 0, 0},
};

const int s_weaponNodeIds[1] = {0x2329};

const WeaponModelDesc s_weaponModel = {s_weaponParts, 1, s_weaponNodeIds, 1};

const WeaponModelPartDesc s_itemParts[1] = {
    {-1, 0x801, WeaponFile::SPCLOMOCHAOGUN_DFF, -1, 0, 0},
};

const int s_itemNodeIds[2] = {0x2328, 0x801};

const WeaponModelDesc s_itemModel = {s_itemParts, 1, s_itemNodeIds, 2};

OmochaoGun::OmochaoGun(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id kind,
                       const WeaponModelDesc *modelDesc)
    : Weapon::WeaponLaserBase(owner, kind) {
    m_type = Weapon::Type::Laser;
    m_hidden = false;
    m_model = new WeaponModel(owner, modelDesc);
    RefreshEffect();
}

OmochaoGun::~OmochaoGun() {
    if (!m_effect.expired()) {
        m_effect.lock()->Deactivate();
    }
    if (m_model) {
        delete m_model;
    }
}

void OmochaoGun::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    Weapon::WeaponBase::SetTransform(position, rotation);
    if (m_model) {
        m_model->SetTransform(position, rotation);
    }
}

void OmochaoGun::Update(float dt) {
    Weapon::WeaponGunBase::Update(dt);
    if (m_model) {
        m_model->Update(dt);
    }
    if (m_firedCount > 0) {
        RefreshEffect();
    }
    if (!m_effect.expired()) {
        if (m_hidden) {
            m_effect.lock()->Hide();
        } else {
            m_effect.lock()->Show();
        }
    }
}

void OmochaoGun::Show() {
    if (m_model) {
        m_model->Show();
    }
    m_hidden = false;
}

void OmochaoGun::Hide() {
    if (m_model) {
        m_model->Hide();
    }
    m_hidden = true;
}

float OmochaoGun::Shoot(const Vector3 &shooterVelocity) {
    Weapon::Bullet::BulletParam params =
        Weapon::MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity);
    params.m_reflectCallback = m_reflectCallback;
    return Fire(params);
}

float OmochaoGun::Shoot(const Vector3 &shooterVelocity, const Vector3 &target) {
    Weapon::Bullet::BulletParam params =
        Weapon::MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity, target);
    params.m_reflectCallback = m_reflectCallback;
    return Fire(params);
}

void OmochaoGun::RefreshEffect() {
    if (!m_effect.expired()) {
        m_effect.lock()->Deactivate();
    }
    m_effect = Weapon::PlayEffectFollowing(m_model->GetFrameMatrix(0), COMMON_EFFECT_SPCL_BL_CHAO2,
                                           m_owner);
}

float OmochaoGun::Fire(const Weapon::Bullet::BulletParam &params) {
    Weapon::Bullet::Create(m_kind, params);
    PlayShotSound();
    AddFiredCount(1);
    return -1.0f;
}

void OmochaoGun::PlayShotSound() {
    Matrix34 *matrix = m_model->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);
    AudioManager::Instance()->Play(SE_SY41_CHAOGUN, &position, 0, SE_OPTION_POSITION);
}

} // namespace

namespace WeaponSpecialOmochaoGun {

void Initialize() {
    RequestResourceByIndex(WeaponFile::SPCLOMOCHAOGUN_DFF, REQUEST_FILE);
    Weapon::Bullet::Initialize(Weapon::Kind::OmochaoGun01);
    Weapon::Bullet::Initialize(Weapon::Kind::OmochaoGun02);
    Weapon::SetAvailable(Weapon::Kind::OmochaoGun01);
    Weapon::SetAvailable(Weapon::Kind::OmochaoGun02);
}

void Finalize() {}

} // namespace WeaponSpecialOmochaoGun

namespace {

const char *OmochaoGun::s_name01 = "OmochaoGun01";

Weapon::WeaponBase *OmochaoGun::Create01(const boost::weak_ptr<CharInfo> &owner) {
    return new OmochaoGun(owner, Weapon::Kind::OmochaoGun01, &s_weaponModel);
}

Weapon::Item *OmochaoGun::CreateItem01() {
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
    SE_WV02_GETWEAPON3,
    1.0f,
    0.5f,
    0.0f,
};

namespace {

const char *OmochaoGun::s_name02 = "OmochaoGun02";

Weapon::WeaponBase *OmochaoGun::Create02(const boost::weak_ptr<CharInfo> &owner) {
    return new OmochaoGun(owner, Weapon::Kind::OmochaoGun02, &s_weaponModel);
}

Weapon::Item *OmochaoGun::CreateItem02() {
    return new Weapon::Item(&s_itemModel);
}

} // namespace

Weapon::Description g_omochaoGun02Description = {
    OmochaoGun::s_name02,
    OmochaoGun::Create02,
    OmochaoGun::CreateItem02,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    20,
    1,
    SE_WV02_GETWEAPON3,
    1.0f,
    0.5f,
    0.0f,
};
