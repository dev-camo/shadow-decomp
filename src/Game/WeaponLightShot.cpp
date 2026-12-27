/* Weapon::LightShot (class name from RTTI, with Weapon::WeaponGunBase as its only direct base): a
 * gun (Kind::LightShot). File name inferred from the class. The names of the static and non-virtual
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

class LightShot : public WeaponGunBase {
  public:
    LightShot(const boost::weak_ptr<CharInfo> &owner);
    virtual ~LightShot();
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

    /* Plays the sound and the effect of a shot at the model's frame 0. */
    void PlayShotEffects();

    static const char *s_name;
};
CHECK_SIZEOF(Weapon::LightShot, 0x3C);

const char *LightShot::s_name = "LightShot";

static const WeaponModelMotionDesc s_motions[1] = {
    {0x68, 0, 0},
};

static const WeaponModelPartDesc s_weaponParts[2] = {
    {-1, 0x2328, 0xB, -1, 0, 0},
    {0x251C, -1, 0xC, 0x59, s_motions, 1},
};

static const int s_weaponNodeIds[1] = {0x2329};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 2, s_weaponNodeIds, 1};

static const WeaponModelPartDesc s_itemParts[2] = {
    {-1, 0x801, 0xB, -1, 0, 0},
    {0x251C, -1, 0xC, 0x59, s_motions, 1},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 2, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline LightShot::LightShot(const boost::weak_ptr<CharInfo> &owner)
    : WeaponGunBase(owner, Kind::LightShot) {
    field_0x1C = new WeaponModel(owner, &s_weaponModel);
}

LightShot::~LightShot() {
    delete field_0x1C;
}

void LightShot::fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation) {
    WeaponGunBase::fn_8005CFF0(position, rotation);
    field_0x1C->SetTransform(position, rotation);
}

void LightShot::Update(float dt) {
    WeaponGunBase::Update(dt);
    field_0x1C->Update(dt);
}

float LightShot::Shoot(const Vector3 &arg) {
    Bullet::Create(Kind::LightShot, MakeBulletParam(this, field_0x1C->GetFrameMatrix(0), arg));
    PlayShotEffects();
    fn_8005EB94(1);
    return 0.5f;
}

float LightShot::ShootAt(const Vector3 &arg, const Vector3 &target) {
    Bullet::Create(Kind::LightShot,
                   MakeBulletParam(this, field_0x1C->GetFrameMatrix(0), arg, target));
    PlayShotEffects();
    fn_8005EB94(1);
    return 0.5f;
}

void LightShot::PlayShotEffects() {
    Matrix34 *matrix = field_0x1C->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(0x200F, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(field_0x1C->GetFrameMatrix(0), 0x15E, m_owner);
}

void LightShot::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(0xB, REQUEST_FILE);
    RequestResourceByIndex(0xC, REQUEST_FILE);
    RequestResourceByIndex(0x59, REQUEST_FILE);
    RequestResourceByIndex(0x68, REQUEST_FILE);
    Bullet::Initialize(Kind::LightShot);
    SetAvailable(Kind::LightShot);
}

void LightShot::Finalize() {
    printf("%s::Finalize\n", s_name);
    Bullet::Finalize(Kind::LightShot);
}

WeaponBase *LightShot::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new LightShot(owner);
}

Item *LightShot::CreateItem() {
    return new Item(&s_itemModel);
}

} // namespace Weapon

/* The gadget type descriptor for "LightShot" (name inferred; USA 0x8051EC38). */
GadgetTypeInfo g_lightShotGadgetTypeInfo = {
    Weapon::LightShot::s_name,
    Weapon::LightShot::Initialize,
    Weapon::LightShot::Finalize,
    0,
    0,
    0x80,
    0xCF,
    4,
    0,
    0,
    0,
};

Weapon::Description g_lightShotDescription = {
    Weapon::LightShot::s_name,
    Weapon::LightShot::Create,
    Weapon::LightShot::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    20,
    3,
    0x2003,
    0.0f,
    0.2f,
    0.0f,
};
