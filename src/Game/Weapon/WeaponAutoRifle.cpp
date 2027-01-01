/* Weapon::AutoRifle (class name from RTTI, with Weapon::WeaponGunBase as its only direct base): a
 * gun (Kind::AutoRifle). File name inferred from the class. The names of the static and non-virtual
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

class AutoRifle : public WeaponGunBase {
  public:
    AutoRifle(const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *modelDesc);
    virtual ~AutoRifle();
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
CHECK_SIZEOF_GC(Weapon::AutoRifle, 0x3C);
CHECK_SIZEOF_PS2(Weapon::AutoRifle, 0x50);

const char *AutoRifle::s_name = "AutoRifle";

static const WeaponModelPartDesc s_weaponParts[1] = {
    {-1, 0x2328, WeaponFile::GUNGUN02_DFF, -1, 0, 0},
};

static const int s_weaponNodeIds[2] = {0x2329, 0x2332};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 1, s_weaponNodeIds, 2};

static const WeaponModelPartDesc s_itemParts[1] = {
    {-1, 0x801, WeaponFile::GUNGUN02_DFF, -1, 0, 0},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 1, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. The parameters are those
 * of the North American Xbox release, which has it as a function (0x2633E0). */
inline AutoRifle::AutoRifle(const boost::weak_ptr<CharInfo> &owner,
                            const WeaponModelDesc *modelDesc)
    : WeaponGunBase(owner, Kind::AutoRifle) {
    m_model = new WeaponModel(owner, modelDesc);
}

AutoRifle::~AutoRifle() {
    delete m_model;
}

void AutoRifle::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    WeaponGunBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
}

void AutoRifle::Update(float dt) {
    WeaponGunBase::Update(dt);
    m_model->Update(dt);
}

float AutoRifle::Shoot(const Vector3 &shooterVelocity) {
    Bullet::Create(m_kind, MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity));
    PlayShotEffects();
    AddFiredCount(1);
    return 0.1f;
}

float AutoRifle::Shoot(const Vector3 &shooterVelocity, const Vector3 &target) {
    Bullet::Create(m_kind,
                   MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity, target));
    PlayShotEffects();
    AddFiredCount(1);
    return 0.1f;
}

void AutoRifle::PlayShotEffects() {
    Matrix34 *matrix = m_model->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(SE_WV10_AUTORIFLE, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(m_model->GetFrameMatrix(0), COMMON_EFFECT_GUN_GUN02, m_owner);
    PlayEffect(m_model->GetFrameMatrix(1), COMMON_EFFECT_GUN_CARTRIDGE_B, m_owner);
}

void AutoRifle::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::GUNGUN02_DFF, REQUEST_FILE);
    Bullet::Initialize(Kind::AutoRifle);
    SetAvailable(Kind::AutoRifle);
}

void AutoRifle::Finalize() {
    printf("%s::Finalize\n", s_name);
    Bullet::Finalize(Kind::AutoRifle);
}

WeaponBase *AutoRifle::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new AutoRifle(owner, &s_weaponModel);
}

Item *AutoRifle::CreateItem() {
    return new Item(&s_itemModel);
}

} // namespace Weapon

/* The gadget type descriptor for "AutoRifle" (name inferred; USA 0x8051E578). */
GadgetTypeInfo g_autoRifleGadgetTypeInfo = {
    Weapon::AutoRifle::s_name,
    Weapon::AutoRifle::Initialize,
    Weapon::AutoRifle::Finalize,
    0,
    0,
    0x80,
    0xCA,
    4,
    0,
    0,
    0,
};

Weapon::Description g_autoRifleDescription = {
    Weapon::AutoRifle::s_name,
    Weapon::AutoRifle::Create,
    Weapon::AutoRifle::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    30,
    1,
    SE_WV02_GETWEAPON3,
    0.4f,
    0.5f,
    0.0f,
};
