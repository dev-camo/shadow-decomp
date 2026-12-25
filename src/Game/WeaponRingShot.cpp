/* Weapon::RingShot (class name from RTTI, with Weapon::WeaponGunBase as its only direct base): a
 * gun weapon of kind 0xA. File name inferred from the class. The names of the static and
 * non-virtual methods are inferred from the code. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/AudioManager.h"
#include "Game/WeaponModel.h"
#include "Game/VariableEditor.h"
#include "Game/WeaponGunBase.h"
#include "Game/WeaponItem.h"
#include "Game/fn_8005E418.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

/* The weapon kind and bullet kind of the RingShot. */
static const int kRingShotKind = 0xA;
static const int kRingShotBulletKind = 0xA;

class RingShot : public WeaponGunBase {
  public:
    RingShot(const boost::weak_ptr<CharInfo> &owner);
    virtual ~RingShot();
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

    /* Plays sound 0x2011 at frame 0 (requiring a live sound manager from
     * AudioManager::Instance()) and spawns effect 0x19B at frame 0 through
     * fn_8005E418. Requires a live field_0x1C model with usable frame-0 storage
     * (field_0x1C->GetFrameMatrix(0) is dereferenced by fn_8040FB08). When m_owner is live,
     * fn_8005E418 derives the effect's time-scale float pointer from offset 0x4 of the object at
     * CharInfo::field_0x60 and releases the owner lock before returning; that float storage must
     * remain valid while the effect is updated (an expired owner falls back to global storage). */
    void PlayShotEffects();

    static const char *s_name;
};
CHECK_SIZEOF(Weapon::RingShot, 0x3C);

const char *RingShot::s_name = "RingShot";

static const UnkWeaponModelSubPart_80063828 s_ringShotSubParts[1] = {
    {0x6A, 0, 0},
};

static const UnkWeaponModelPart_8006465C s_weaponParts[3] = {
    {-1, 0x2328, 0x10, -1, 0, 0},
    {0x251C, -1, 0x11, 0x5B, s_ringShotSubParts, 1},
    {0x251C, -1, 0x12, -1, 0, 0},
};

static const int s_weaponNumbers[1] = {0x2329};

static const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 3, s_weaponNumbers, 1};

static const UnkWeaponModelPart_8006465C s_itemParts[3] = {
    {-1, 0x2328, 0x10, -1, 0, 0},
    {0x251C, -1, 0x11, 0x5B, s_ringShotSubParts, 1},
    {0x251C, -1, 0x12, -1, 0, 0},
};

static const int s_itemNumbers[2] = {0x2328, 0x801};

static const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 3, s_itemNumbers, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline RingShot::RingShot(const boost::weak_ptr<CharInfo> &owner)
    : WeaponGunBase(owner, kRingShotKind) {
    field_0x1C = new WeaponModel(owner, &s_weaponModel);
}

RingShot::~RingShot() {
    delete field_0x1C;
}

void RingShot::fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation) {
    WeaponGunBase::fn_8005CFF0(position, rotation);
    field_0x1C->fn_800632E8(position, rotation);
}

void RingShot::Update(float dt) {
    WeaponGunBase::Update(dt);
    field_0x1C->fn_800632A0(dt);
}

float RingShot::Shoot(const Vector3 &arg) {
    fn_80051C34(kRingShotBulletKind, fn_80069424(this, field_0x1C->GetFrameMatrix(0), arg));
    PlayShotEffects();
    fn_8005EB94(1);
    return 1.0f;
}

float RingShot::ShootAt(const Vector3 &arg, const Vector3 &target) {
    fn_80051C34(kRingShotBulletKind, fn_80069298(this, field_0x1C->GetFrameMatrix(0), arg, target));
    PlayShotEffects();
    fn_8005EB94(1);
    return 1.0f;
}

void RingShot::PlayShotEffects() {
    /* Matching workaround: the frame's matrix is a named local so MWCC copies
     * WeaponModel::GetFrameMatrix's return value through r0 before setting up fn_8040FB08. Revisit
     * when another form with the same code is found. */
    Matrix34 *matrix = field_0x1C->GetFrameMatrix(0);
    Vector3 position = fn_8040FB08(matrix);

    AudioManager::Instance()->Play(0x2011, &position, 0, SE_OPTION_POSITION, 0, 0);
    fn_8005E418(field_0x1C->GetFrameMatrix(0), 0x19B, m_owner);
}

void RingShot::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(0x10, REQUEST_FILE);
    RequestResourceByIndex(0x11, REQUEST_FILE);
    RequestResourceByIndex(0x12, REQUEST_FILE);
    RequestResourceByIndex(0x5B, REQUEST_FILE);
    RequestResourceByIndex(0x6A, REQUEST_FILE);
    fn_80051CC8(kRingShotBulletKind);
    fn_8005B760(kRingShotKind);
}

/* Matching workaround: stands in for a function that the linker removed. That it was in this file
 * is inferred. Game/TVehicleCarMove.cpp has kept the space of VariableBasic<float>'s virtual table
 * (USA (GUPE8P) 0x8053BEA4) without its contents, so an earlier file in the link order had the copy
 * that the linker chose and then dropped. In the E3 2005 prototype (G9SJ8P) four of the earlier
 * files use the class. Three of them (BulletCannon, BulletHoming and WeaponRocketLauncher) keep all
 * of their .data in the released game, and the class is not in it. The fourth is this file: in the
 * prototype, Initialize ends with this code (0x80081604-0x80081680), and 0x800844F4 returns the
 * weapons' group. Revisit if a build that keeps the function turns up. */
void UnkDeadStripped_8006480C(Sonicteam::Gindows::Utility::VariableEditor::VariableGroup *weapons) {
    using namespace Sonicteam::Gindows::Utility::VariableEditor;
    VariableGroup *group = new VariableGroup(RingShot::s_name);
    if (group != 0) {
        weapons->Add(group);
        group->Add(new VariableBasic<float>("ShootReaction", &g_ringShotDescription.shootReaction,
                                            0.0f, 1.0f, 0.0625f));
    }
}

void RingShot::Finalize() {
    printf("%s::Finalize\n", s_name);
    fn_80051C80(kRingShotBulletKind);
}

WeaponBase *RingShot::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new RingShot(owner);
}

Item *RingShot::CreateItem() {
    return new Item(&s_itemModel);
}

} // namespace Weapon

/* The gadget type descriptor for "RingShot" (name inferred; USA 0x8051EDA8). */
GadgetTypeInfo g_ringShotGadgetTypeInfo = {
    Weapon::RingShot::s_name,
    Weapon::RingShot::Initialize,
    Weapon::RingShot::Finalize,
    0,
    0,
    0x80,
    0xD1,
    4,
    0,
    0,
    0,
};

/* The weapon description record for "RingShot" (name inferred; USA 0x8051EDCC). */
UnkWeaponDescription_8005B9D4 g_ringShotDescription = {
    Weapon::RingShot::s_name,
    Weapon::RingShot::Create,
    Weapon::RingShot::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    0x14,
    3,
    0x2003,
    0.0f,
    0.2f,
    0.0f,
};
