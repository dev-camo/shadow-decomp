/* Weapon::SubMachineGun (class name from RTTI, with Weapon::WeaponGunBase as its only direct base):
 * a gun (Kind::SubMachineGun). File name inferred from the class. The names of the static and
 * non-virtual methods are inferred from the code. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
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

class SubMachineGun : public WeaponGunBase {
  public:
    SubMachineGun(const boost::weak_ptr<CharInfo> &owner);
    virtual ~SubMachineGun();
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    virtual void Update(float dt);
    virtual float Shoot(const Vector3 &shooterVelocity);
    virtual float Shoot(const Vector3 &shooterVelocity, const Vector3 &target);

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    /* Plays the sound and the effects of a shot at the model's frames. */
    void PlayShotEffects();

    static const char *s_name;
};
CHECK_SIZEOF_GC(Weapon::SubMachineGun, 0x3C);
CHECK_SIZEOF_PS2(Weapon::SubMachineGun, 0x50);

const char *SubMachineGun::s_name = "SubMachineGun";

static const WeaponModelPartDesc s_weaponParts[1] = {
    {-1, 0x2328, WeaponFile::GUNGUN01_DFF, -1, 0, 0},
};

static const int s_weaponNodeIds[2] = {0x2329, 0x2332};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 1, s_weaponNodeIds, 2};

static const WeaponModelPartDesc s_itemParts[1] = {
    {-1, 0x801, WeaponFile::GUNGUN01_DFF, -1, 0, 0},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 1, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline SubMachineGun::SubMachineGun(const boost::weak_ptr<CharInfo> &owner)
    : WeaponGunBase(owner, Kind::SubMachineGun) {
    m_model = new WeaponModel(owner, &s_weaponModel);
}

void SubMachineGun::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::GUNGUN01_DFF, REQUEST_FILE);
    Bullet::Initialize(Kind::SubMachineGun);
    SetAvailable(Kind::SubMachineGun);
}

void SubMachineGun::Finalize() {
    printf("%s::Finalize\n", s_name);
    Bullet::Finalize(Kind::SubMachineGun);
}

SubMachineGun::~SubMachineGun() {
    delete m_model;
}

void SubMachineGun::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    WeaponGunBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
}

void SubMachineGun::Update(float dt) {
    WeaponGunBase::Update(dt);
    m_model->Update(dt);
}

float SubMachineGun::Shoot(const Vector3 &shooterVelocity) {
    Bullet::Create(Kind::SubMachineGun,
                   MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity));
    PlayShotEffects();
    AddFiredCount(1);
    return 1.0f / 12.0f;
}

float SubMachineGun::Shoot(const Vector3 &shooterVelocity, const Vector3 &target) {
    Bullet::Create(Kind::SubMachineGun,
                   MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity, target));
    PlayShotEffects();
    AddFiredCount(1);
    return 1.0f / 12.0f;
}

void SubMachineGun::PlayShotEffects() {
    Matrix34 *matrix = m_model->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(SE_WV09_MACHINEGUN, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(m_model->GetFrameMatrix(0), COMMON_EFFECT_GUN_GUN01, m_owner);
    PlayEffect(m_model->GetFrameMatrix(1), COMMON_EFFECT_GUN_CARTRIDGE_A, m_owner);
}

WeaponBase *SubMachineGun::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new SubMachineGun(owner);
}

Item *SubMachineGun::CreateItem() {
    return new Item(&s_itemModel);
}

} // namespace Weapon

/* The gadget type descriptor for "SubMachineGun" (name inferred; USA 0x8051F810). */
GadgetTypeInfo g_subMachineGunGadgetTypeInfo = {
    Weapon::SubMachineGun::s_name,
    Weapon::SubMachineGun::Initialize,
    Weapon::SubMachineGun::Finalize,
    0,
    0,
    0x80,
    0xC9,
    4,
    0,
    0,
    0,
};

Weapon::Description g_subMachineGunDescription = {
    Weapon::SubMachineGun::s_name,
    Weapon::SubMachineGun::Create,
    Weapon::SubMachineGun::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    20,
    1,
    SE_WV02_GETWEAPON3,
    0.4f,
    0.4f,
    0.0f,
};
