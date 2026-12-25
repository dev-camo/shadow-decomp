/* Weapon::HandGun (class name from RTTI, with Weapon::WeaponGunBase as its only direct base): a
 * gun weapon of kind 1. File name inferred from the class. The names of the static and non-virtual
 * methods are inferred from the code. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include <cstdio>
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/AudioManager.h"
#include "Game/WeaponModel.h"
#include "Game/WeaponGunBase.h"
#include "Game/WeaponItem.h"
#include "Game/fn_8005E418.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

/* The weapon kind and bullet kind of the HandGun. */
static const int kHandGunKind = 1;
static const int kHandGunBulletKind = 1;

class HandGun : public WeaponGunBase {
  public:
    HandGun(const boost::weak_ptr<CharInfo> &owner);
    virtual ~HandGun();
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

    /* Triggers model action 1 via fn_80063258, plays sound 0x2008 at frame 0 (requiring a live
     * sound manager from AudioManager::Instance()), and spawns effects 0x147
     * (at frame 0) and 0xD1 (at frame 1, falling back to frame 0 when index 1 is out of range)
     * through fn_8005E418. Requires a live field_0x1C model with usable frame-0 storage
     * (field_0x1C->GetFrameMatrix(0) is dereferenced by fn_8040FB08, and
     * field_0x1C->GetFrameMatrix(1) returns frame 0's matrix when the model has fewer than two
     * frames). When m_owner is live, fn_8005E418 derives each effect's time-scale float pointer
     * from offset 0x4 of the object at CharInfo::field_0x60 and releases the owner lock before
     * returning; that float storage must remain valid while the effects are updated (an expired
     * owner falls back to global storage). */
    void PlayShotEffects();

    static const char *s_name;
};
CHECK_SIZEOF(Weapon::HandGun, 0x3C);

const char *HandGun::s_name = "HandGun";

static const UnkWeaponModelSubPart_80063828 s_handGunSubParts[2] = {
    {-1, 0, 0},
    {0x74, 0, 0},
};

static const UnkWeaponModelPart_8006465C s_weaponParts[1] = {
    {-1, 0x2328, 0x39, 0x63, s_handGunSubParts, 2},
};

static const int s_weaponNumbers[2] = {0x2329, 0x2332};

static const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 1, s_weaponNumbers, 2};

static const UnkWeaponModelPart_8006465C s_itemParts[1] = {
    {-1, 0x801, 0x39, -1, 0, 0},
};

static const int s_itemNumbers[2] = {0x2328, 0x801};

static const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 1, s_itemNumbers, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline HandGun::HandGun(const boost::weak_ptr<CharInfo> &owner)
    : WeaponGunBase(owner, kHandGunKind) {
    field_0x1C = new WeaponModel(owner, &s_weaponModel);
}

void HandGun::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(0x39, REQUEST_FILE);
    RequestResourceByIndex(0x63, REQUEST_FILE);
    RequestResourceByIndex(0x74, REQUEST_FILE);
    fn_80051CC8(kHandGunBulletKind);
    fn_8005B760(kHandGunKind);
}

void HandGun::Finalize() {
    printf("%s::Finalize\n", s_name);
    fn_80051C80(kHandGunBulletKind);
}

HandGun::~HandGun() {
    delete field_0x1C;
}

void HandGun::fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation) {
    WeaponGunBase::fn_8005CFF0(position, rotation);
    field_0x1C->fn_800632E8(position, rotation);
}

void HandGun::Update(float dt) {
    WeaponGunBase::Update(dt);
    field_0x1C->fn_800632A0(dt);
}

float HandGun::Shoot(const Vector3 &arg) {
    fn_80051C34(m_kind, fn_80069424(this, field_0x1C->GetFrameMatrix(0), arg));
    PlayShotEffects();
    fn_8005EB94(1);
    return -1.0f;
}

float HandGun::ShootAt(const Vector3 &arg, const Vector3 &target) {
    fn_80051C34(m_kind, fn_80069298(this, field_0x1C->GetFrameMatrix(0), arg, target));
    PlayShotEffects();
    fn_8005EB94(1);
    return -1.0f;
}

void HandGun::PlayShotEffects() {
    field_0x1C->fn_80063258(1);
    /* Matching workaround: the frame's matrix is a named local so MWCC copies
     * WeaponModel::GetFrameMatrix's return value through r0 before setting up fn_8040FB08. Revisit
     * when another form with the same code is found. */
    Matrix34 *matrix = field_0x1C->GetFrameMatrix(0);
    Vector3 position = fn_8040FB08(matrix);

    AudioManager::Instance()->Play(0x2008, &position, 0, SE_OPTION_POSITION, 0, 0);
    fn_8005E418(field_0x1C->GetFrameMatrix(0), 0x147, m_owner);
    fn_8005E418(field_0x1C->GetFrameMatrix(1), 0xD1, m_owner);
}

WeaponBase *HandGun::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new HandGun(owner);
}

Item *HandGun::CreateItem() {
    return new Item(&s_itemModel);
}

} // namespace Weapon

/* The gadget type descriptor for "HandGun" (name inferred; USA 0x8051EB68). */
GadgetTypeInfo g_handGunGadgetTypeInfo = {
    Weapon::HandGun::s_name,
    Weapon::HandGun::Initialize,
    Weapon::HandGun::Finalize,
    0,
    0,
    0x80,
    0xC8,
    4,
    0,
    0,
    0,
};

/* The weapon description record for "HandGun" (name inferred; USA 0x8051EB8C). */
UnkWeaponDescription_8005B9D4 g_handGunDescription = {
    Weapon::HandGun::s_name,
    Weapon::HandGun::Create,
    Weapon::HandGun::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    0xA,
    1,
    0x2002,
    0.0f,
    0.2f,
    0.0f,
};
