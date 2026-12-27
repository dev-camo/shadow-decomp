/* Weapon::Vulcan (class name from RTTI, with Weapon::WeaponGunBase as its only direct base): a gun
 * (Kind::Vulcan). File name inferred from the class. The names of the static and non-virtual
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

class Vulcan : public WeaponGunBase {
  public:
    Vulcan(const boost::weak_ptr<CharInfo> &owner);
    virtual ~Vulcan();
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

    /* Starts the model's motion 1 and plays the sound and the effects of a shot at its frames. */
    void PlayShotEffects();

    static const char *s_name;
};
CHECK_SIZEOF(Weapon::Vulcan, 0x3C);

const char *Vulcan::s_name = "Vulcan";

static const WeaponModelMotionDesc s_motions[2] = {
    {-1, 0, 0},
    {0x75, 0, 0},
};

static const WeaponModelPartDesc s_weaponParts[1] = {
    {-1, 0x2328, 0x3D, 0x64, s_motions, 2},
};

static const int s_weaponNodeIds[2] = {0x2329, 0x2332};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 1, s_weaponNodeIds, 2};

static const WeaponModelPartDesc s_itemParts[1] = {
    {-1, 0x801, 0x3D, -1, 0, 0},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 1, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline Vulcan::Vulcan(const boost::weak_ptr<CharInfo> &owner) : WeaponGunBase(owner, Kind::Vulcan) {
    field_0x1C = new WeaponModel(owner, &s_weaponModel);
}

Vulcan::~Vulcan() {
    delete field_0x1C;
}

void Vulcan::fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation) {
    WeaponGunBase::fn_8005CFF0(position, rotation);
    field_0x1C->SetTransform(position, rotation);
}

void Vulcan::Update(float dt) {
    WeaponGunBase::Update(dt);
    field_0x1C->Update(dt);
}

float Vulcan::Shoot(const Vector3 &arg) {
    Bullet::Create(Kind::Vulcan, MakeBulletParam(this, field_0x1C->GetFrameMatrix(0), arg));
    PlayShotEffects();
    fn_8005EB94(1);
    return 1.0f / 12.0f;
}

float Vulcan::ShootAt(const Vector3 &arg, const Vector3 &target) {
    Bullet::Create(Kind::Vulcan, MakeBulletParam(this, field_0x1C->GetFrameMatrix(0), arg, target));
    PlayShotEffects();
    fn_8005EB94(1);
    return 1.0f / 12.0f;
}

void Vulcan::PlayShotEffects() {
    field_0x1C->SetMotion(1);
    Matrix34 *matrix = field_0x1C->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(0x200C, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(field_0x1C->GetFrameMatrix(0), 0x17E, m_owner);
    PlayEffect(field_0x1C->GetFrameMatrix(1), 0xDE, m_owner);
}

void Vulcan::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(0x3D, REQUEST_FILE);
    RequestResourceByIndex(0x64, REQUEST_FILE);
    RequestResourceByIndex(0x75, REQUEST_FILE);
    Bullet::Initialize(Kind::Vulcan);
    SetAvailable(Kind::Vulcan);
}

void Vulcan::Finalize() {
    printf("%s::Finalize\n", s_name);
    Bullet::Finalize(Kind::Vulcan);
}

WeaponBase *Vulcan::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new Vulcan(owner);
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
    0x2002,
    0.5f,
    0.3f,
    0.0f,
};
