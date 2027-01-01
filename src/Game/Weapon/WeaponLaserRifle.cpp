/* LaserRifle (class name from RTTI, with Weapon::WeaponLaserBase as its direct base). The file name
 * and unnamed namespace come from the RTTI name "@unnamed@WeaponLaserRifle_cpp@::LaserRifle". The
 * out-of-line copies of WeaponLaserBase's constructor and destructor and of BulletParam's copy
 * constructor follow their first callers here. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Gadget/GadgetTypeInfo.h"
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
#include "Game/Weapon/WeaponUtility.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <cstdio>

namespace {

class LaserRifle : public Weapon::WeaponLaserBase {
  public:
    LaserRifle(const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *modelDesc);
    virtual ~LaserRifle();
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    virtual void Update(float dt);
    virtual float Shoot(const Vector3 &shooterVelocity);
    virtual float Shoot(const Vector3 &shooterVelocity, const Vector3 &target);

    float Fire(const Weapon::Bullet::BulletParam &params);
    void PlayShotEffects();

    static Weapon::WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItem();
    static void Finalize();
    static void Initialize();

    static const char *s_name;
};
CHECK_SIZEOF_GC(LaserRifle, 0x48);
CHECK_SIZEOF_PS2(LaserRifle, 0x60);

const char *LaserRifle::s_name = "LaserRifle";

const WeaponModelPartDesc s_weaponParts[3] = {
    {-1, 0x2328, WeaponFile::GUNLASER00_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::GUNLASER00GLARE_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::GUNLASER00LIGHT_DFF, -1, 0, 0},
};

const int s_weaponNodeIds[1] = {0x2329};

const WeaponModelDesc s_weaponModel = {s_weaponParts, 3, s_weaponNodeIds, 1};

const WeaponModelPartDesc s_itemParts[3] = {
    {-1, 0x801, WeaponFile::GUNLASER00_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::GUNLASER00GLARE_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::GUNLASER00LIGHT_DFF, -1, 0, 0},
};

const int s_itemNodeIds[2] = {0x2328, 0x801};

const WeaponModelDesc s_itemModel = {s_itemParts, 3, s_itemNodeIds, 2};

LaserRifle::LaserRifle(const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *modelDesc)
    : Weapon::WeaponLaserBase(owner, Weapon::Kind::LaserRifle) {
    m_type = Weapon::Type::Laser;
    m_model = new WeaponModel(owner, modelDesc);
}

LaserRifle::~LaserRifle() {
    delete m_model;
}

void LaserRifle::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    Weapon::WeaponBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
}

void LaserRifle::Update(float dt) {
    Weapon::WeaponGunBase::Update(dt);
    m_model->Update(dt);
}

float LaserRifle::Shoot(const Vector3 &shooterVelocity) {
    Weapon::Bullet::BulletParam params =
        Weapon::MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity);
    params.m_reflectCallback = m_reflectCallback;
    return Fire(params);
}

float LaserRifle::Shoot(const Vector3 &shooterVelocity, const Vector3 &target) {
    Weapon::Bullet::BulletParam params =
        Weapon::MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity, target);
    params.m_reflectCallback = m_reflectCallback;
    return Fire(params);
}

float LaserRifle::Fire(const Weapon::Bullet::BulletParam &params) {
    Weapon::Bullet::Create(Weapon::Kind::LaserRifle, params);
    PlayShotEffects();
    AddFiredCount(1);
    return -1.0f;
}

void LaserRifle::PlayShotEffects() {
    Matrix34 *matrix = m_model->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);
    AudioManager::Instance()->Play(SE_WV40_LASERIFLE, &position, 0, SE_OPTION_POSITION, 0, 0);
    Weapon::PlayEffect(m_model->GetFrameMatrix(0), COMMON_EFFECT_GUN_LASER, m_owner);
}

void LaserRifle::Initialize() {
    std::printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::GUNLASER00_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::GUNLASER00GLARE_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::GUNLASER00LIGHT_DFF, REQUEST_FILE);
    Weapon::Bullet::Initialize(Weapon::Kind::LaserRifle);
    Weapon::SetAvailable(Weapon::Kind::LaserRifle);
}

void LaserRifle::Finalize() {
    std::printf("%s::Finalize\n", s_name);
    Weapon::Bullet::Finalize(Weapon::Kind::LaserRifle);
}

Weapon::WeaponBase *LaserRifle::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new LaserRifle(owner, &s_weaponModel);
}

Weapon::Item *LaserRifle::CreateItem() {
    return new Weapon::Item(&s_itemModel);
}

} // namespace

GadgetTypeInfo g_laserRifleGadgetTypeInfo = {
    LaserRifle::s_name,
    LaserRifle::Initialize,
    LaserRifle::Finalize,
    0,
    0,
    0x80,
    0x00F1,
    4,
    0,
    0,
    0,
};

Weapon::Description g_laserRifleDescription = {
    LaserRifle::s_name,
    LaserRifle::Create,
    LaserRifle::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    20,
    1,
    SE_WV02_GETWEAPON3,
    0.5f,
    0.4f,
    0.0f,
};
