/* Weapon::EggGun (class name from RTTI, with Weapon::WeaponGunBase as its only direct base): a gun
 * (Kind::EggGun). File name inferred from the class. The names of the static and non-virtual
 * methods are inferred from the code. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include <cstdio>
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/Bullet.h"
#include "Game/AudioManager.h"
#include "Game/WeaponModel.h"
#include "Game/WeaponGunBase.h"
#include "Game/Weapon.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponEffect.h"
#include "Game/ResourceRequest.h"
#include "Game/WeaponUtility.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

class EggGun : public WeaponGunBase {
  public:
    EggGun(const boost::weak_ptr<CharInfo> &owner);
    virtual ~EggGun();
    /* Forwards field_0x1C unchecked after construction; requires a live model. */
    virtual void fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation);
    /* Forwards field_0x1C unchecked after construction; requires a live model. */
    virtual void Update(float dt);
    /* Requires a live field_0x1C model with usable frame 0 storage. */
    virtual float Shoot(const Vector3 &arg);
    /* Requires a live field_0x1C model with usable frame 0 storage. */
    virtual float ShootAt(const Vector3 &arg, const Vector3 &target);

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    /* Starts the model's motion 1 and plays the sound and the effects of a shot at its frames. */
    void PlayShotEffects();

    static const char *s_name;
};
CHECK_SIZEOF(Weapon::EggGun, 0x3C);

const char *EggGun::s_name = "EggGun";

static const WeaponModelPartDesc s_weaponParts[2] = {
    {-1, 0x2328, 0x32, -1, 0, 0},
    {0x233C, -1, 0x33, -1, 0, 0},
};

static const int s_weaponNodeIds[2] = {0x2329, 0x2332};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 2, s_weaponNodeIds, 2};

static const WeaponModelPartDesc s_itemParts[2] = {
    {-1, 0x801, 0x32, -1, 0, 0},
    {0x233C, -1, 0x33, -1, 0, 0},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 2, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline EggGun::EggGun(const boost::weak_ptr<CharInfo> &owner) : WeaponGunBase(owner, Kind::EggGun) {
    field_0x1C = new WeaponModel(owner, &s_weaponModel);
}

EggGun::~EggGun() {
    delete field_0x1C;
}

void EggGun::fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation) {
    WeaponGunBase::fn_8005CFF0(position, rotation);
    field_0x1C->SetTransform(position, rotation);
}

void EggGun::Update(float dt) {
    WeaponGunBase::Update(dt);
    field_0x1C->Update(dt);
}

float EggGun::Shoot(const Vector3 &arg) {
    Bullet::Create(Kind::EggGun, MakeBulletParam(this, field_0x1C->GetFrameMatrix(0), arg));
    PlayShotEffects();
    fn_8005EB94(1);
    return -1.0f;
}

float EggGun::ShootAt(const Vector3 &arg, const Vector3 &target) {
    Bullet::Create(Kind::EggGun, MakeBulletParam(this, field_0x1C->GetFrameMatrix(0), arg, target));
    PlayShotEffects();
    fn_8005EB94(1);
    return -1.0f;
}

void EggGun::PlayShotEffects() {
    field_0x1C->SetMotion(1);

    Matrix34 *matrix = field_0x1C->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(0x200E, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(field_0x1C->GetFrameMatrix(0), 0x147, m_owner);
    PlayEffect(field_0x1C->GetFrameMatrix(1), 0xD1, m_owner);
}

WeaponBase *EggGun::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new EggGun(owner);
}

Item *EggGun::CreateItem() {
    return new Item(&s_itemModel);
}

void EggGun::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(0x32, REQUEST_FILE);
    RequestResourceByIndex(0x33, REQUEST_FILE);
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
    0x2004,
    1.0f,
    0.2f,
    0.0f,
};
