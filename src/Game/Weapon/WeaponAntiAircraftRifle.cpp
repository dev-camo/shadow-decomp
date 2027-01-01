/* Weapon::AntiAircraftRifle (class name from RTTI, with Weapon::WeaponGunBase as its only direct
 * base): a gun (Kind::AntiAircraftRifle). File name inferred from the class. The names of the
 * static and non-virtual methods are inferred from the code. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Gadget/GadgetTypeInfo.h"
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

class AntiAircraftRifle : public WeaponGunBase {
  public:
    AntiAircraftRifle(const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *modelDesc);
    virtual ~AntiAircraftRifle();
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    virtual void Update(float dt);
    /* Fires a bullet of the kind m_kind from the model's frame 0, plays the shot effects there
     * (without an owner) and COMMON_EFFECT_GUN_CARTRIDGE_C at frame 1, and advances the shot
     * state. */
    virtual float Shoot(const Vector3 &shooterVelocity);
    /* Fires a targeted bullet of the kind m_kind from the model's frame 0, plays the shot effects
     * there (without an owner) and COMMON_EFFECT_GUN_CARTRIDGE_C at frame 1, and advances the shot
     * state. */
    virtual float Shoot(const Vector3 &shooterVelocity, const Vector3 &target);

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    /* Plays the sound and the effect of a shot at matrix, which must not be null. */
    static void PlayShotEffects(const Matrix34 *matrix, const boost::weak_ptr<CharInfo> &owner);
    /* Calls PlayShotEffects without an owner (same matrix and sound-manager preconditions). */
    static void PlayShotEffectsAt(const Matrix34 *matrix);

    static const char *s_name;
};
CHECK_SIZEOF_GC(Weapon::AntiAircraftRifle, 0x3C);
CHECK_SIZEOF_PS2(Weapon::AntiAircraftRifle, 0x50);

const char *AntiAircraftRifle::s_name = "AntiAircraftRifle";

static const WeaponModelPartDesc s_weaponParts[1] = {
    {-1, 0x2328, WeaponFile::GUNGUN03_DFF, -1, 0, 0},
};

static const int s_weaponNodeIds[2] = {0x2329, 0x2332};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 1, s_weaponNodeIds, 2};

static const WeaponModelPartDesc s_itemParts[1] = {
    {-1, 0x801, WeaponFile::GUNGUN03_DFF, -1, 0, 0},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 1, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. The parameters are those
 * of the North American Xbox release, which has it as a function (0x262B00). */
inline AntiAircraftRifle::AntiAircraftRifle(const boost::weak_ptr<CharInfo> &owner,
                                            const WeaponModelDesc *modelDesc)
    : WeaponGunBase(owner, Kind::AntiAircraftRifle) {
    m_model = new WeaponModel(owner, modelDesc);
}

AntiAircraftRifle::~AntiAircraftRifle() {
    delete m_model;
}

void AntiAircraftRifle::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    WeaponGunBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
}

void AntiAircraftRifle::Update(float dt) {
    WeaponGunBase::Update(dt);
    m_model->Update(dt);
}

float AntiAircraftRifle::Shoot(const Vector3 &shooterVelocity) {
    Bullet::Create(m_kind, MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity));
    PlayShotEffects(m_model->GetFrameMatrix(0), g_noCharInfo);
    PlayEffect(m_model->GetFrameMatrix(1), COMMON_EFFECT_GUN_CARTRIDGE_C, m_owner);
    AddFiredCount(1);
    return 1.0f / 6.0f;
}

float AntiAircraftRifle::Shoot(const Vector3 &shooterVelocity, const Vector3 &target) {
    Bullet::Create(m_kind,
                   MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity, target));
    PlayShotEffects(m_model->GetFrameMatrix(0), g_noCharInfo);
    PlayEffect(m_model->GetFrameMatrix(1), COMMON_EFFECT_GUN_CARTRIDGE_C, m_owner);
    AddFiredCount(1);
    return 1.0f / 6.0f;
}

void AntiAircraftRifle::PlayShotEffects(const Matrix34 *matrix,
                                        const boost::weak_ptr<CharInfo> &owner) {
    Vector3 position = GetTranslation(matrix);
    AudioManager::Instance()->Play(SE_WV11_ANTIAIRCRAFT, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(matrix, COMMON_EFFECT_GUN_GUN03, owner);
}

void AntiAircraftRifle::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::GUNGUN03_DFF, REQUEST_FILE);
    Bullet::Initialize(Kind::AntiAircraftRifle);
    SetAvailable(Kind::AntiAircraftRifle);
}

void AntiAircraftRifle::Finalize() {
    printf("%s::Finalize\n", s_name);
    Bullet::Finalize(Kind::AntiAircraftRifle);
}

WeaponBase *AntiAircraftRifle::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new AntiAircraftRifle(owner, &s_weaponModel);
}

Item *AntiAircraftRifle::CreateItem() {
    return new Item(&s_itemModel);
}

void AntiAircraftRifle::PlayShotEffectsAt(const Matrix34 *matrix) {
    PlayShotEffects(matrix, g_noCharInfo);
}

} // namespace Weapon

/* The gadget type descriptor for "AntiAircraftRifle" (name inferred; USA 0x8051E410). */
GadgetTypeInfo g_antiAircraftRifleGadgetTypeInfo = {
    Weapon::AntiAircraftRifle::s_name,
    Weapon::AntiAircraftRifle::Initialize,
    Weapon::AntiAircraftRifle::Finalize,
    0,
    0,
    0x80,
    0xCB,
    4,
    0,
    0,
    0,
};

Weapon::Description g_antiAircraftRifleDescription = {
    Weapon::AntiAircraftRifle::s_name,
    Weapon::AntiAircraftRifle::Create,
    Weapon::AntiAircraftRifle::CreateItem,
    Weapon::AntiAircraftRifle::PlayShotEffectsAt,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    30,
    1,
    SE_WV02_GETWEAPON3,
    0.66666f,
    0.5f,
    0.0f,
};
