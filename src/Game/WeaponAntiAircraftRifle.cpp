/* Weapon::AntiAircraftRifle (class name from RTTI, with Weapon::WeaponGunBase as its only direct
 * base): a gun (Kind::AntiAircraftRifle). File name inferred from the class. The names of the
 * static and non-virtual methods are inferred from the code. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/CharInfo.h"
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

class AntiAircraftRifle : public WeaponGunBase {
  public:
    AntiAircraftRifle(const boost::weak_ptr<CharInfo> &owner);
    virtual ~AntiAircraftRifle();
    /* Forwards field_0x1C unchecked after construction; requires a live model. */
    virtual void fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation);
    /* Forwards field_0x1C unchecked after construction; requires a live model. */
    virtual void Update(float dt);
    /* Fires a bullet of the kind m_kind from the model's frame 0, plays the shot effects there
     * (without an owner) and effect 0xDE at frame 1, and advances the shot state. */
    virtual float Shoot(const Vector3 &arg);
    /* Fires a targeted bullet of the kind m_kind from the model's frame 0, plays the shot effects
     * there (without an owner) and effect 0xDE at frame 1, and advances the shot state. */
    virtual float ShootAt(const Vector3 &arg, const Vector3 &target);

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
CHECK_SIZEOF(Weapon::AntiAircraftRifle, 0x3C);

const char *AntiAircraftRifle::s_name = "AntiAircraftRifle";

static const WeaponModelPartDesc s_weaponParts[1] = {
    {-1, 0x2328, 0x3C, -1, 0, 0},
};

static const int s_weaponNodeIds[2] = {0x2329, 0x2332};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 1, s_weaponNodeIds, 2};

static const WeaponModelPartDesc s_itemParts[1] = {
    {-1, 0x801, 0x3C, -1, 0, 0},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 1, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline AntiAircraftRifle::AntiAircraftRifle(const boost::weak_ptr<CharInfo> &owner)
    : WeaponGunBase(owner, Kind::AntiAircraftRifle) {
    field_0x1C = new WeaponModel(owner, &s_weaponModel);
}

AntiAircraftRifle::~AntiAircraftRifle() {
    delete field_0x1C;
}

void AntiAircraftRifle::fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation) {
    WeaponGunBase::fn_8005CFF0(position, rotation);
    field_0x1C->SetTransform(position, rotation);
}

void AntiAircraftRifle::Update(float dt) {
    WeaponGunBase::Update(dt);
    field_0x1C->Update(dt);
}

float AntiAircraftRifle::Shoot(const Vector3 &arg) {
    Bullet::Create(m_kind, MakeBulletParam(this, field_0x1C->GetFrameMatrix(0), arg));
    PlayShotEffects(field_0x1C->GetFrameMatrix(0), g_noCharInfo);
    PlayEffect(field_0x1C->GetFrameMatrix(1), 0xDE, m_owner);
    fn_8005EB94(1);
    return 1.0f / 6.0f;
}

float AntiAircraftRifle::ShootAt(const Vector3 &arg, const Vector3 &target) {
    Bullet::Create(m_kind, MakeBulletParam(this, field_0x1C->GetFrameMatrix(0), arg, target));
    PlayShotEffects(field_0x1C->GetFrameMatrix(0), g_noCharInfo);
    PlayEffect(field_0x1C->GetFrameMatrix(1), 0xDE, m_owner);
    fn_8005EB94(1);
    return 1.0f / 6.0f;
}

void AntiAircraftRifle::PlayShotEffects(const Matrix34 *matrix,
                                        const boost::weak_ptr<CharInfo> &owner) {
    Vector3 position = GetTranslation(matrix);
    AudioManager::Instance()->Play(0x200B, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(matrix, 0x158, owner);
}

void AntiAircraftRifle::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(0x3C, REQUEST_FILE);
    Bullet::Initialize(Kind::AntiAircraftRifle);
    SetAvailable(Kind::AntiAircraftRifle);
}

void AntiAircraftRifle::Finalize() {
    printf("%s::Finalize\n", s_name);
    Bullet::Finalize(Kind::AntiAircraftRifle);
}

WeaponBase *AntiAircraftRifle::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new AntiAircraftRifle(owner);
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
    0x2002,
    0.66666f,
    0.5f,
    0.0f,
};
