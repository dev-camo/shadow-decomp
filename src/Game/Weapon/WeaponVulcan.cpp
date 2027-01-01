/* Weapon::Vulcan (class name from RTTI, with Weapon::WeaponGunBase as its only direct base): a gun
 * (Kind::Vulcan). File name inferred from the class. The names of the static and non-virtual
 * methods are inferred from the code. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include <cstdio>
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Weapon/WeaponFile.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/WeaponGunBase.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Weapon/WeaponItem.h"
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Weapon/WeaponUtility.h"
#include "Game/Math/Geometry.h"
#include "Game/Sound/SoundId.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

class Vulcan : public WeaponGunBase {
  public:
    Vulcan(const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *modelDesc);
    virtual ~Vulcan();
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
CHECK_SIZEOF_GC(Weapon::Vulcan, 0x3C);
CHECK_SIZEOF_PS2(Weapon::Vulcan, 0x50);

const char *Vulcan::s_name = "Vulcan";

static const WeaponModelMotionDesc s_motions[2] = {
    {-1, 0, 0},
    {WeaponFile::GUNGUN04_SHOT_MTN, 0, 0},
};

static const WeaponModelPartDesc s_weaponParts[1] = {
    {-1, 0x2328, WeaponFile::GUNGUN04_DFF, WeaponFile::GUNGUN04_BON, s_motions, 2},
};

static const int s_weaponNodeIds[2] = {0x2329, 0x2332};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 1, s_weaponNodeIds, 2};

static const WeaponModelPartDesc s_itemParts[1] = {
    {-1, 0x801, WeaponFile::GUNGUN04_DFF, -1, 0, 0},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 1, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. The parameters are those
 * of the North American Xbox release, which has it as a function (0x273AD0). */
inline Vulcan::Vulcan(const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *modelDesc)
    : WeaponGunBase(owner, Kind::Vulcan) {
    m_model = new WeaponModel(owner, modelDesc);
}

Vulcan::~Vulcan() {
    delete m_model;
}

void Vulcan::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    WeaponGunBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
}

void Vulcan::Update(float dt) {
    WeaponGunBase::Update(dt);
    m_model->Update(dt);
}

float Vulcan::Shoot(const Vector3 &shooterVelocity) {
    Bullet::Create(Kind::Vulcan,
                   MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity));
    PlayShotEffects();
    AddFiredCount(1);
    return 1.0f / 12.0f;
}

float Vulcan::Shoot(const Vector3 &shooterVelocity, const Vector3 &target) {
    Bullet::Create(Kind::Vulcan,
                   MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity, target));
    PlayShotEffects();
    AddFiredCount(1);
    return 1.0f / 12.0f;
}

void Vulcan::PlayShotEffects() {
    m_model->SetMotion(1);
    Matrix34 *matrix = m_model->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(SE_WV12_VULCAN, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(m_model->GetFrameMatrix(0), COMMON_EFFECT_GUN_GUN04, m_owner);
    PlayEffect(m_model->GetFrameMatrix(1), COMMON_EFFECT_GUN_CARTRIDGE_C, m_owner);
}

void Vulcan::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::GUNGUN04_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::GUNGUN04_BON, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::GUNGUN04_SHOT_MTN, REQUEST_FILE);
    Bullet::Initialize(Kind::Vulcan);
    SetAvailable(Kind::Vulcan);
}

void Vulcan::Finalize() {
    printf("%s::Finalize\n", s_name);
    Bullet::Finalize(Kind::Vulcan);
}

WeaponBase *Vulcan::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new Vulcan(owner, &s_weaponModel);
}

Item *Vulcan::CreateItem() {
    return new Item(&s_itemModel);
}

} // namespace Weapon

/* The gadget type descriptor for "Vulcan" (name inferred; USA 0x8051F978). */
GadgetTypeInfo g_vulcanGadgetTypeInfo = {
    Weapon::Vulcan::s_name,
    Weapon::Vulcan::Initialize,
    Weapon::Vulcan::Finalize,
    0,
    0,
    0x80,
    0xCC,
    4,
    0,
    0,
    0,
};

Weapon::Description g_vulcanDescription = {
    Weapon::Vulcan::s_name,
    Weapon::Vulcan::Create,
    Weapon::Vulcan::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    40,
    3,
    SE_WV02_GETWEAPON3,
    0.5f,
    0.3f,
    0.0f,
};
