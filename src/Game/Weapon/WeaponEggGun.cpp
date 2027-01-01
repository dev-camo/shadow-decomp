/* Weapon::EggGun (class name from RTTI, with Weapon::WeaponGunBase as its only direct base): a gun
 * (Kind::EggGun). File name inferred from the class. The names of the static and non-virtual
 * methods are inferred from the code. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include <cstdio>
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Weapon/WeaponFile.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/WeaponGunBase.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Weapon/WeaponItem.h"
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Weapon/WeaponUtility.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

class EggGun : public WeaponGunBase {
  public:
    EggGun(const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *modelDesc);
    virtual ~EggGun();
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    virtual void Update(float dt);
    virtual float Shoot(const Vector3 &shooterVelocity);
    virtual float Shoot(const Vector3 &shooterVelocity, const Vector3 &target);

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    /* Starts the model's motion 1 and plays the sound and the effects of a shot at its frames. */
    void PlayShotEffects();

    static const char *s_name;
};
CHECK_SIZEOF_GC(Weapon::EggGun, 0x3C);
CHECK_SIZEOF_PS2(Weapon::EggGun, 0x50);

const char *EggGun::s_name = "EggGun";

static const WeaponModelPartDesc s_weaponParts[2] = {
    {-1, 0x2328, WeaponFile::EGGGUN00_DFF, -1, 0, 0},
    {0x233C, -1, WeaponFile::EGGGUN00LIGHT_DFF, -1, 0, 0},
};

static const int s_weaponNodeIds[2] = {0x2329, 0x2332};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 2, s_weaponNodeIds, 2};

static const WeaponModelPartDesc s_itemParts[2] = {
    {-1, 0x801, WeaponFile::EGGGUN00_DFF, -1, 0, 0},
    {0x233C, -1, WeaponFile::EGGGUN00LIGHT_DFF, -1, 0, 0},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 2, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. The parameters are those
 * of the North American Xbox release, which has it as a function (0x265DC0). */
inline EggGun::EggGun(const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *modelDesc)
    : WeaponGunBase(owner, Kind::EggGun) {
    m_model = new WeaponModel(owner, modelDesc);
}

EggGun::~EggGun() {
    delete m_model;
}

void EggGun::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    WeaponGunBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
}

void EggGun::Update(float dt) {
    WeaponGunBase::Update(dt);
    m_model->Update(dt);
}

float EggGun::Shoot(const Vector3 &shooterVelocity) {
    Bullet::Create(Kind::EggGun,
                   MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity));
    PlayShotEffects();
    AddFiredCount(1);
    return -1.0f;
}

float EggGun::Shoot(const Vector3 &shooterVelocity, const Vector3 &target) {
    Bullet::Create(Kind::EggGun,
                   MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity, target));
    PlayShotEffects();
    AddFiredCount(1);
    return -1.0f;
}

void EggGun::PlayShotEffects() {
    m_model->SetMotion(1);

    Matrix34 *matrix = m_model->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(SE_WV14_EGGGUN, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(m_model->GetFrameMatrix(0), COMMON_EFFECT_GUN_GUN00, m_owner);
    PlayEffect(m_model->GetFrameMatrix(1), COMMON_EFFECT_GUN_CARTRIDGE_A, m_owner);
}

WeaponBase *EggGun::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new EggGun(owner, &s_weaponModel);
}

Item *EggGun::CreateItem() {
    return new Item(&s_itemModel);
}

void EggGun::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::EGGGUN00_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::EGGGUN00LIGHT_DFF, REQUEST_FILE);
    Bullet::Initialize(Kind::EggGun);
    SetAvailable(Kind::EggGun);
}

void EggGun::Finalize() {
    printf("%s::Finalize\n", s_name);
    Bullet::Finalize(Kind::EggGun);
}

} // namespace Weapon

GadgetTypeInfo g_eggGunGadgetTypeInfo = {
    Weapon::EggGun::s_name,
    Weapon::EggGun::Initialize,
    Weapon::EggGun::Finalize,
    0,
    0,
    0x80,
    0xCE,
    4,
    0,
    0,
    0,
};

Weapon::Description g_eggGunDescription = {
    Weapon::EggGun::s_name,
    Weapon::EggGun::Create,
    Weapon::EggGun::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    20,
    1,
    SE_WV04_GETWEAPON5,
    1.0f,
    0.2f,
    0.0f,
};
