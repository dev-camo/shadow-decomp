/* Weapon::RocketLauncher (class name from RTTI, with Weapon::WeaponLockonBase as its only direct
 * base): lock-on rocket launcher shared by RocketLauncher4 (lock-on 4, type 0x13) and
 * RocketLauncher8 (lock-on 8, type 0x14). File name inferred from the class. The names of the
 * static and non-virtual methods are inferred from the code. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/CharInfo.h"
#include "Game/GadgetTypeInfo.h"
/* Matching workaround: TNumEdit.h is included only for the RTTI records at the start of the
 * unit's .rodata/.data/.sdata (emitted by its stand-in inline functions); revisit when the
 * original TNumEdit debug registration is recovered. */
#include "Game/TNumEdit.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWeaponModel_800631FC.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponLockonBase.h"
#include "Game/fn_8005E418.h"
#include "Game/fn_8006_resource_list.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

/* Lock-on counts, weapon types, and bullet kinds for RocketLauncher4 and RocketLauncher8. */
static const int kRocketLauncher4LockonType = 4;
static const int kRocketLauncher4Type = 0x13;
static const int kRocketLauncher4BulletKind = 0x13;

static const int kRocketLauncher8LockonType = 8;
static const int kRocketLauncher8Type = 0x14;
static const int kRocketLauncher8BulletKind = 0x14;

/* Non-const static shot interval stored in .sdata (0.25f; name inferred). */
static float s_shotInterval = 0.25f;

class RocketLauncher : public WeaponLockonBase {
  public:
    RocketLauncher(const boost::weak_ptr<CharInfo> &owner, int lockonType, int weaponType,
                   const UnkWeaponModelDesc_8006465C *modelDesc);
    virtual ~RocketLauncher();
    /* Forwards field_0x1C unchecked after construction; requires a live model. */
    virtual void fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation);
    /* Advances the base lock-on weapon and field_0x1C model by dt, updates lock-on tracking from
     * frame 1 (fn_80063234 falls back to frame 0 when index 1 is out of range) with range
     * fn_80051AC8(field_0x14), and advances the lock-on timer. Requires a live field_0x1C model
     * with usable frame-0 storage. */
    virtual void Update(float dt);
    /* Overrides WeaponBase::fn_8005C0DC (which returns false) to return true. */
    virtual bool fn_8005C0DC();
    /* Plays lock-on sound 0x201D (requiring a live sound manager from
     * UnkSoundManagerSingleton_80053164::Instance()). */
    virtual void fn_80276BB4();
    /* Fires a rocket from frame (frameIndex + 2) (fn_80063234 falls back to frame 0 when out of
     * range, though negative indices are not rejected), plays backblast and shot effects, advances
     * lock-on shot state, and returns s_shotInterval. Requires a live field_0x1C model with usable
     * frame-0 storage, a non-negative (frameIndex + 2), and the PlayBackblastEffects and
     * PlayShotEffects preconditions. */
    virtual float fn_80276BE4(const boost::shared_ptr<LockonTarget> &target, int frameIndex);

    static WeaponBase *Create4(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem4();
    static void Finalize4();
    static void Initialize4();

    static WeaponBase *Create8(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem8();
    static void Finalize8();
    static void Initialize8();

    /* Plays sound 0x201E at matrix's translation (requiring a non-null matrix and a live sound
     * manager from UnkSoundManagerSingleton_80053164::Instance()) and spawns effect 0x166 at matrix
     * through fn_8005E418. When owner is live, fn_8005E418 derives the effect's time-scale float
     * pointer from offset 0x4 of the object at CharInfo::field_0x60 and releases the owner lock
     * before returning; that float storage must remain valid while the effect is updated (an
     * expired owner falls back to global storage). */
    static void PlayShotEffects(int kind, const Fn8040Matrix34 *matrix,
                                const boost::weak_ptr<CharInfo> &owner);
    /* Forwards kRocketLauncher4Type, matrix, and lbl_805EF980 to PlayShotEffects (same matrix and
     * sound-manager preconditions). */
    static void PlayShotEffectsAt(const Fn8040Matrix34 *matrix);

    /* Triggers model action 0 via fn_80063258 and spawns effect 0x169 at frame 0 through
     * fn_8005E418. Requires a live field_0x1C model with usable frame-0 storage. When m_owner is
     * live, fn_8005E418 derives the effect's time-scale float pointer from offset 0x4 of the object
     * at CharInfo::field_0x60 and releases the owner lock before returning; that float storage must
     * remain valid while the effect is updated (an expired owner falls back to global storage). */
    void PlayBackblastEffects();

    static const char *s_name4;
    static int s_ammo4;
    static const char *s_name8;
    static int s_ammo8;
};
CHECK_SIZEOF(Weapon::RocketLauncher, 0x3C);

const char *RocketLauncher::s_name4 = "RocketLauncher4";
int RocketLauncher::s_ammo4 = 12;

static const UnkWeaponModelPart_8006465C s_weaponParts4[2] = {
    {-1, 0x2328, 0x43, -1, 0, 0},
    {0x233C, -1, 0x44, -1, 0, 0},
};

static const int s_weaponNumbers4[6] = {0x2332, 0x2346, 0x2329, 0x232A, 0x232B, 0x232C};

static const UnkWeaponModelDesc_8006465C s_weaponModel4 = {s_weaponParts4, 2, s_weaponNumbers4, 6};

static const UnkWeaponModelPart_8006465C s_itemParts4[2] = {
    {-1, 0x801, 0x43, -1, 0, 0},
    {0x233C, -1, 0x44, -1, 0, 0},
};

static const int s_itemNumbers4[2] = {0x2328, 0x801};

static const UnkWeaponModelDesc_8006465C s_itemModel4 = {s_itemParts4, 2, s_itemNumbers4, 2};

const char *RocketLauncher::s_name8 = "RocketLauncher8";
int RocketLauncher::s_ammo8 = 24;

static const UnkWeaponModelPart_8006465C s_weaponParts8[2] = {
    {-1, 0x2328, 0x45, -1, 0, 0},
    {0x233C, -1, 0x46, -1, 0, 0},
};

static const int s_weaponNumbers8[10] = {
    0x2332, 0x2346, 0x2329, 0x232A, 0x232B, 0x232C, 0x232D, 0x232E, 0x232F, 0x2330,
};

static const UnkWeaponModelDesc_8006465C s_weaponModel8 = {s_weaponParts8, 2, s_weaponNumbers8, 10};

static const UnkWeaponModelPart_8006465C s_itemParts8[2] = {
    {-1, 0x801, 0x45, -1, 0, 0},
    {0x233C, -1, 0x46, -1, 0, 0},
};

static const int s_itemNumbers8[2] = {0x2328, 0x801};

static const UnkWeaponModelDesc_8006465C s_itemModel8 = {s_itemParts8, 2, s_itemNumbers8, 2};

/* inline: the original has no out-of-line constructor; Create4 and Create8 expand it. */
inline RocketLauncher::RocketLauncher(const boost::weak_ptr<CharInfo> &owner, int lockonType,
                                      int weaponType, const UnkWeaponModelDesc_8006465C *modelDesc)
    : WeaponLockonBase(owner, lockonType, weaponType) {
    field_0x1C = new UnkWeaponModel_800631FC(owner, modelDesc);
}

RocketLauncher::~RocketLauncher() {
    delete field_0x1C;
}

void RocketLauncher::fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    WeaponLockonBase::fn_8005CFF0(position, rotation);
    fn_800632E8(field_0x1C, position, rotation);
}

void RocketLauncher::Update(float dt) {
    WeaponLockonBase::fn_8005FAF0(dt);
    fn_800632A0(field_0x1C, dt);
    fn_8005F854(fn_80063234(field_0x1C, 1), fn_80051AC8(field_0x14));
    fn_8005FACC(dt);
}

float RocketLauncher::fn_80276BE4(const boost::shared_ptr<LockonTarget> &target, int frameIndex) {
    Fn8040Matrix34 *matrix = fn_80063234(field_0x1C, frameIndex + 2);
    fn_80051C34(field_0x14, fn_800690E4(this, matrix, target));
    PlayBackblastEffects();
    PlayShotEffects(field_0x14, matrix, GetOwner());
    fn_8005F878(1);
    return s_shotInterval;
}

void RocketLauncher::fn_80276BB4() {
    fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x201D, 0, 0);
}

void RocketLauncher::PlayShotEffects(int kind, const Fn8040Matrix34 *matrix,
                                     const boost::weak_ptr<CharInfo> &owner) {
    (void)kind;
    /* fn_8040FB08 only reads matrix's translation column (USA 0x8040FB08). */
    Fn8040Vector3 position = fn_8040FB08(const_cast<Fn8040Matrix34 *>(matrix));
    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x201E, &position, 0, 1);
    fn_8005E418(matrix, 0x166, owner);
}

void RocketLauncher::PlayBackblastEffects() {
    fn_80063258(field_0x1C, 0);
    fn_8005E418(fn_80063234(field_0x1C, 0), 0x169, m_owner);
}

void RocketLauncher::Initialize4() {
    printf("%s::Initialize\n", s_name4);
    fn_8006B50C(0x43, 0);
    fn_8006B50C(0x44, 0);
    fn_80051CC8(kRocketLauncher4BulletKind);
    fn_8005B760(kRocketLauncher4Type);
}

void RocketLauncher::Finalize4() {
    printf("%s::Finalize\n", s_name4);
    fn_80051C80(kRocketLauncher4BulletKind);
}

WeaponBase *RocketLauncher::Create4(const boost::weak_ptr<CharInfo> &owner) {
    return new RocketLauncher(owner, kRocketLauncher4LockonType, kRocketLauncher4Type,
                              &s_weaponModel4);
}

Item *RocketLauncher::CreateItem4() {
    return new Item(&s_itemModel4);
}

void RocketLauncher::PlayShotEffectsAt(const Fn8040Matrix34 *matrix) {
    PlayShotEffects(kRocketLauncher4Type, matrix, lbl_805EF980);
}

void RocketLauncher::Initialize8() {
    printf("%s::Initialize\n", s_name8);
    fn_8006B50C(0x45, 0);
    fn_8006B50C(0x46, 0);
    fn_80051CC8(kRocketLauncher8BulletKind);
    fn_8005B760(kRocketLauncher8Type);
}

void RocketLauncher::Finalize8() {
    printf("%s::Finalize\n", s_name8);
    fn_80051C80(kRocketLauncher8BulletKind);
}

WeaponBase *RocketLauncher::Create8(const boost::weak_ptr<CharInfo> &owner) {
    return new RocketLauncher(owner, kRocketLauncher8LockonType, kRocketLauncher8Type,
                              &s_weaponModel8);
}

Item *RocketLauncher::CreateItem8() {
    return new Item(&s_itemModel8);
}

bool RocketLauncher::fn_8005C0DC() {
    return true;
}

} // namespace Weapon

/* The gadget type descriptor for "RocketLauncher4" (name inferred; USA 0x8051EE84). */
GadgetTypeInfo g_rocketLauncher4GadgetTypeInfo = {
    Weapon::RocketLauncher::s_name4,
    Weapon::RocketLauncher::Initialize4,
    Weapon::RocketLauncher::Finalize4,
    0,
    0,
    0x80,
    0xE7,
    4,
    0,
    0,
    0,
};

/* The weapon description record for "RocketLauncher4" (name inferred; USA 0x8051EEA8).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * storing 1.0f and 5.0f in __sinit. Revisit when the original initializer is found. */
UnkWeaponDescription_8005B9D4 g_rocketLauncher4Description = {
    Weapon::RocketLauncher::s_name4,
    Weapon::RocketLauncher::Create4,
    Weapon::RocketLauncher::CreateItem4,
    Weapon::RocketLauncher::PlayShotEffectsAt,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    Weapon::RocketLauncher::s_ammo4,
    1,
    0x2002,
    1.0f,
    1.0f,
    0.4f,
};

/* The gadget type descriptor for "RocketLauncher8" (name inferred; USA 0x8051EED8). */
GadgetTypeInfo g_rocketLauncher8GadgetTypeInfo = {
    Weapon::RocketLauncher::s_name8,
    Weapon::RocketLauncher::Initialize8,
    Weapon::RocketLauncher::Finalize8,
    0,
    0,
    0x80,
    0xE8,
    4,
    0,
    0,
    0,
};

/* The weapon description record for "RocketLauncher8" (name inferred; USA 0x8051EEFC).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * storing 1.0f and 5.0f in __sinit. Revisit when the original initializer is found. */
UnkWeaponDescription_8005B9D4 g_rocketLauncher8Description = {
    Weapon::RocketLauncher::s_name8,
    Weapon::RocketLauncher::Create8,
    Weapon::RocketLauncher::CreateItem8,
    0,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    Weapon::RocketLauncher::s_ammo8,
    1,
    0x2002,
    1.0f,
    1.0f,
    0.4f,
};
