/* Weapon::AutoRifle (class name from RTTI, with Weapon::WeaponGunBase as its only direct base): a
 * gun (Kind::AutoRifle). File name inferred from the class. The names of the static and non-virtual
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

class AutoRifle : public WeaponGunBase {
  public:
    AutoRifle(const boost::weak_ptr<CharInfo> &owner);
    virtual ~AutoRifle();
    /* Forwards field_0x1C unchecked after construction; requires a live model. */
    virtual void fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation);
    /* Forwards field_0x1C unchecked after construction; requires a live model. */
    virtual void Update(float dt);
    /* Fires a bullet from frame 0, plays shot effects, and advances shot state. Requires a live
     * field_0x1C model with usable frame-0 storage and the PlayShotEffects preconditions. */
    virtual float Shoot(const Vector3 &arg);
    /* Fires a targeted bullet from frame 0, plays shot effects, and advances shot state. Requires
     * a live field_0x1C model with usable frame-0 storage and the PlayShotEffects preconditions. */
    virtual float ShootAt(const Vector3 &arg, const Vector3 &target);

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    /* Plays the sound and the effects of a shot at the model's frames. */
    void PlayShotEffects();

    static const char *s_name;
};
CHECK_SIZEOF(Weapon::AutoRifle, 0x3C);

const char *AutoRifle::s_name = "AutoRifle";

static const WeaponModelPartDesc s_weaponParts[1] = {
    {-1, 0x2328, 0x3B, -1, 0, 0},
};

static const int s_weaponNodeIds[2] = {0x2329, 0x2332};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 1, s_weaponNodeIds, 2};

static const WeaponModelPartDesc s_itemParts[1] = {
    {-1, 0x801, 0x3B, -1, 0, 0},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 1, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline AutoRifle::AutoRifle(const boost::weak_ptr<CharInfo> &owner)
    : WeaponGunBase(owner, Kind::AutoRifle) {
    field_0x1C = new WeaponModel(owner, &s_weaponModel);
}

AutoRifle::~AutoRifle() {
    delete field_0x1C;
}

void AutoRifle::fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation) {
    WeaponGunBase::fn_8005CFF0(position, rotation);
    field_0x1C->SetTransform(position, rotation);
}

void AutoRifle::Update(float dt) {
    WeaponGunBase::Update(dt);
    field_0x1C->Update(dt);
}

float AutoRifle::Shoot(const Vector3 &arg) {
    Bullet::Create(m_kind, MakeBulletParam(this, field_0x1C->GetFrameMatrix(0), arg));
    PlayShotEffects();
    fn_8005EB94(1);
    return 0.1f;
}

float AutoRifle::ShootAt(const Vector3 &arg, const Vector3 &target) {
    Bullet::Create(m_kind, MakeBulletParam(this, field_0x1C->GetFrameMatrix(0), arg, target));
    PlayShotEffects();
    fn_8005EB94(1);
    return 0.1f;
}

void AutoRifle::PlayShotEffects() {
    Matrix34 *matrix = field_0x1C->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(0x200A, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(field_0x1C->GetFrameMatrix(0), 0x152, m_owner);
    PlayEffect(field_0x1C->GetFrameMatrix(1), 0xD0, m_owner);
}

void AutoRifle::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(0x3B, REQUEST_FILE);
    Bullet::Initialize(Kind::AutoRifle);
    SetAvailable(Kind::AutoRifle);
}

void AutoRifle::Finalize() {
    printf("%s::Finalize\n", s_name);
    Bullet::Finalize(Kind::AutoRifle);
}

WeaponBase *AutoRifle::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new AutoRifle(owner);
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
    0x2002,
    0.4f,
    0.5f,
    0.0f,
};
