/* WormShooterBase (class name from RTTI, with Weapon::WeaponLockonBase as its only direct base):
 * the lock-on weapon of the three weapon types 0x15, 0x16 and 0x17, "WormShooter",
 * "WideWormShooter" and "BigWormShooter". The file name and the class's unnamed namespace come
 * from the RTTI name "@unnamed@WeaponWormShooter_cpp@::WormShooterBase". Besides its own model,
 * the weapon owns one worm model per lock-on target, which Update places at the frames of its
 * model. The names of the static and non-virtual methods and of the static
 * members are inferred from the code. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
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
#include "Game/fn_8006_resource_list.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_array.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace {

/* The weapon type (also the bullet kind) and the number of lock-on targets of each of the three
 * weapon types. */
const int kWormShooterType = 0x15;
const int kWormShooterLockonCount = 2;
const int kWideWormShooterType = 0x16;
const int kWideWormShooterLockonCount = 6;
const int kBigWormShooterType = 0x17;
const int kBigWormShooterLockonCount = 2;

class WormShooterBase : public Weapon::WeaponLockonBase {
  public:
    /* Builds the weapon's model from weaponModel and lockonCount worm models from wormModel,
     * passing each worm to fn_80063154, which reads the worm's first word unchecked (USA
     * (GUPE8P) 0x80063160), so every allocation must succeed. The destructor deletes the worms;
     * m_worms frees the pointer array. */
    WormShooterBase(const boost::weak_ptr<CharInfo> &owner, int weaponType, int lockonCount,
                    const UnkWeaponModelDesc_8006465C *weaponModel,
                    const UnkWeaponModelDesc_8006465C *wormModel);
    virtual ~WormShooterBase();
    /* Forwards field_0x1C unchecked after construction; requires a live model. */
    virtual void fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation);
    /* Advances the base lock-on weapon and the field_0x1C model by dt, updates lock-on tracking
     * from frame 0 with range fn_80051AC8(field_0x14) and advances the lock-on timer. Then it
     * passes the worms already fired (the first field_0x40) to fn_80063154, places the next ones
     * up to fn_8005F9C8() at frames i + 1 of the model (starting at field_0x40 + 1, so above
     * frame 1 once worms were fired) and passes them to fn_80063130, and passes the rest up to
     * fn_8005F9EC() to fn_80063154. Each of the three bounds (field_0x40, fn_8005F9C8() and
     * fn_8005F9EC()) must be within the lock-on count the worms were built for; none is
     * checked, and the first two are used even when they exceed fn_8005F9EC(). */
    virtual void Update(float dt);
    /* Overrides WeaponBase::fn_8005C0DC (which returns false) to return true. */
    virtual bool fn_8005C0DC();
    /* Plays lock-on sound 0x2020 (requiring a live sound manager from
     * UnkSoundManagerSingleton_80053164::Instance()). */
    virtual void fn_80276BB4();
    /* Fires the worm at frame (frameIndex + 1) of the model, counts it as fired, plays the shot
     * sound and advances the lock-on shot state; returns the time to the next shot. Requires a
     * live field_0x1C model with a usable frame 0: fn_80063234 calls
     * UnkModel_8006465C::GetFrameMatrix, whose signed test (USA (GUPE8P) 0x80064150) sends an
     * index at or above the frame count to frame 0, while a negative index is not caught.
     * frameIndex + 1 becomes field_0x40, the next update's first loop bound, so it must not
     * exceed the lock-on count. */
    virtual float fn_80276BE4(const boost::shared_ptr<Weapon::LockonTarget> &target,
                              int frameIndex);

    static Weapon::WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItem();
    static void Finalize();
    static void Initialize();
    static void PlayShotSoundAt(const Fn8040Matrix34 *matrix);

    static Weapon::WeaponBase *CreateWide(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItemWide();
    static void FinalizeWide();
    static void InitializeWide();
    static void PlayShotSoundAtWide(const Fn8040Matrix34 *matrix);

    static Weapon::WeaponBase *CreateBig(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItemBig();
    static void FinalizeBig();
    static void InitializeBig();
    static void PlayShotSoundAtBig(const Fn8040Matrix34 *matrix);

    /* Plays sound 0x2021 at matrix's translation (requiring a non-null matrix and a live sound
     * manager from UnkSoundManagerSingleton_80053164::Instance()). kind and owner are not
     * used. */
    static void PlayShotSound(int kind, const Fn8040Matrix34 *matrix,
                              const boost::weak_ptr<CharInfo> &owner);

    static const char *s_name;
    static int s_ammo;
    static const char *s_nameWide;
    static int s_ammoWide;
    static const char *s_nameBig;
    static int s_ammoBig;

    /* One worm model per lock-on target (fn_8005F9EC() of them). */
    /* 0x3C */ boost::scoped_array<UnkWeaponModel_800631FC *> m_worms;
    /* The number of worms fired from the current lock-on (frameIndex + 1 of the last shot). */
    /* 0x40 */ int field_0x40;
};
CHECK_SIZEOF(WormShooterBase, 0x44);
CHECK_OFFSETOF(WormShooterBase, m_worms, 0x3C);
CHECK_OFFSETOF(WormShooterBase, field_0x40, 0x40);

const char *WormShooterBase::s_name = "WormShooter";
int WormShooterBase::s_ammo = 6;

const UnkWeaponModelPart_8006465C s_wormParts[1] = {
    {-1, -1, 0x2D, -1, 0, 0},
};

const UnkWeaponModelDesc_8006465C s_wormModel = {s_wormParts, 1, 0, 0};

const UnkWeaponModelPart_8006465C s_weaponParts[3] = {
    {-1, 0x2328, 0x29, -1, 0, 0},
    {0x238C, -1, 0x23, -1, 0, 0},
    {0x238C, -1, 0x24, -1, 0, 0},
};

const int s_weaponNumbers[3] = {0x2329, 0x2329, 0x232A};

const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 3, s_weaponNumbers, 3};

const UnkWeaponModelPart_8006465C s_itemParts[3] = {
    {-1, 0x801, 0x29, -1, 0, 0},
    {0x238C, -1, 0x23, -1, 0, 0},
    {0x238C, -1, 0x24, -1, 0, 0},
};

const int s_itemNumbers[2] = {0x2328, 0x801};

const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 3, s_itemNumbers, 2};

const char *WormShooterBase::s_nameWide = "WideWormShooter";
int WormShooterBase::s_ammoWide = 0x12;

const UnkWeaponModelPart_8006465C s_wormPartsWide[1] = {
    {-1, -1, 0x2D, -1, 0, 0},
};

const UnkWeaponModelDesc_8006465C s_wormModelWide = {s_wormPartsWide, 1, 0, 0};

const UnkWeaponModelPart_8006465C s_weaponPartsWide[3] = {
    {-1, 0x2328, 0x2A, -1, 0, 0},
    {0x238C, -1, 0x25, -1, 0, 0},
    {0x238C, -1, 0x26, -1, 0, 0},
};

const int s_weaponNumbersWide[7] = {0x2329, 0x2329, 0x232A, 0x232B, 0x232C, 0x232D, 0x232E};

const UnkWeaponModelDesc_8006465C s_weaponModelWide = {s_weaponPartsWide, 3, s_weaponNumbersWide,
                                                       7};

const UnkWeaponModelPart_8006465C s_itemPartsWide[3] = {
    {-1, 0x801, 0x2A, -1, 0, 0},
    {0x238C, -1, 0x25, -1, 0, 0},
    {0x238C, -1, 0x26, -1, 0, 0},
};

const int s_itemNumbersWide[2] = {0x2328, 0x801};

const UnkWeaponModelDesc_8006465C s_itemModelWide = {s_itemPartsWide, 3, s_itemNumbersWide, 2};

const char *WormShooterBase::s_nameBig = "BigWormShooter";
int WormShooterBase::s_ammoBig = 8;

const UnkWeaponModelPart_8006465C s_wormPartsBig[1] = {
    {-1, -1, 0x2C, -1, 0, 0},
};

const UnkWeaponModelDesc_8006465C s_wormModelBig = {s_wormPartsBig, 1, 0, 0};

const UnkWeaponModelPart_8006465C s_weaponPartsBig[3] = {
    {-1, 0x2328, 0x2B, -1, 0, 0},
    {0x238C, -1, 0x27, -1, 0, 0},
    {0x238C, -1, 0x28, -1, 0, 0},
};

const int s_weaponNumbersBig[3] = {0x2329, 0x2329, 0x232A};

const UnkWeaponModelDesc_8006465C s_weaponModelBig = {s_weaponPartsBig, 3, s_weaponNumbersBig, 3};

const UnkWeaponModelPart_8006465C s_itemPartsBig[3] = {
    {-1, 0x801, 0x2B, -1, 0, 0},
    {0x238C, -1, 0x27, -1, 0, 0},
    {0x238C, -1, 0x28, -1, 0, 0},
};

const int s_itemNumbersBig[2] = {0x2328, 0x801};

const UnkWeaponModelDesc_8006465C s_itemModelBig = {s_itemPartsBig, 3, s_itemNumbersBig, 2};

WormShooterBase::WormShooterBase(const boost::weak_ptr<CharInfo> &owner, int weaponType,
                                 int lockonCount, const UnkWeaponModelDesc_8006465C *weaponModel,
                                 const UnkWeaponModelDesc_8006465C *wormModel)
    : Weapon::WeaponLockonBase(owner, lockonCount, weaponType) {
    field_0x1C = new UnkWeaponModel_800631FC(owner, weaponModel);
    m_worms.reset(new UnkWeaponModel_800631FC *[lockonCount]);
    for (int i = 0; i < lockonCount; i++) {
        UnkWeaponModel_800631FC *worm = new UnkWeaponModel_800631FC(owner, wormModel);
        fn_80063154(worm);
        m_worms[i] = worm;
    }
    field_0x40 = 0;
}

WormShooterBase::~WormShooterBase() {
    delete field_0x1C;
    int count = fn_8005F9EC();
    for (int i = 0; i < count; i++) {
        delete m_worms[i];
        m_worms[i] = 0;
    }
}

void WormShooterBase::fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    WeaponLockonBase::fn_8005CFF0(position, rotation);
    fn_800632E8(field_0x1C, position, rotation);
}

void WormShooterBase::Update(float dt) {
    WeaponLockonBase::fn_8005FAF0(dt);
    fn_800632A0(field_0x1C, dt);
    fn_8005F854(fn_80063234(field_0x1C, 0), fn_80051AC8(field_0x14));
    fn_8005FACC(dt);

    int ready = fn_8005F9C8();
    if (ready == 0) {
        field_0x40 = 0;
    }
    int i;
    for (i = 0; i < field_0x40; i++) {
        fn_80063154(m_worms[i]);
    }
    for (; i < ready; i++) {
        Fn8040Matrix34 *matrix = fn_80063234(field_0x1C, i + 1);
        fn_800632C4(m_worms[i], matrix);
        fn_80063130(m_worms[i]);
    }
    int count = fn_8005F9EC();
    for (; i < count; i++) {
        fn_80063154(m_worms[i]);
    }
}

float WormShooterBase::fn_80276BE4(const boost::shared_ptr<Weapon::LockonTarget> &target,
                                   int frameIndex) {
    Fn8040Matrix34 *matrix = fn_80063234(field_0x1C, frameIndex + 1);
    field_0x40 = frameIndex + 1;
    fn_80051C34(field_0x14, fn_800690E4(this, matrix, target));
    PlayShotSound(field_0x14, matrix, GetOwner());
    fn_8005F878(1);
    return 0.25f;
}

void WormShooterBase::fn_80276BB4() {
    fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x2020, 0, 0);
}

void WormShooterBase::PlayShotSound(int kind, const Fn8040Matrix34 *matrix,
                                    const boost::weak_ptr<CharInfo> &owner) {
    (void)kind;
    (void)owner;
    /* fn_8040FB08 only reads matrix's translation column (USA 0x8040FB08). */
    Fn8040Vector3 position(fn_8040FB08(const_cast<Fn8040Matrix34 *>(matrix)));
    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x2021, &position, 0, 1);
}

void WormShooterBase::Initialize() {
    printf("%s::Initialize\n", s_name);
    fn_8006B50C(0x23, 0);
    fn_8006B50C(0x24, 0);
    fn_8006B50C(0x29, 0);
    fn_8006B50C(0x2D, 0);
    fn_80051CC8(kWormShooterType);
    fn_8005B760(kWormShooterType);
}

void WormShooterBase::Finalize() {
    printf("%s::Finalize\n", s_name);
    fn_80051C80(kWormShooterType);
}

Weapon::WeaponBase *WormShooterBase::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new WormShooterBase(owner, kWormShooterType, kWormShooterLockonCount, &s_weaponModel,
                               &s_wormModel);
}

Weapon::Item *WormShooterBase::CreateItem() {
    return new Weapon::Item(&s_itemModel);
}

void WormShooterBase::PlayShotSoundAt(const Fn8040Matrix34 *matrix) {
    PlayShotSound(kWormShooterType, matrix, lbl_805EF980);
}

void WormShooterBase::InitializeWide() {
    printf("%s::Initialize\n", s_nameWide);
    fn_8006B50C(0x25, 0);
    fn_8006B50C(0x26, 0);
    fn_8006B50C(0x2A, 0);
    fn_8006B50C(0x2D, 0);
    fn_80051CC8(kWideWormShooterType);
    fn_8005B760(kWideWormShooterType);
}

void WormShooterBase::FinalizeWide() {
    printf("%s::Finalize\n", s_nameWide);
    fn_80051C80(kWideWormShooterType);
}

Weapon::WeaponBase *WormShooterBase::CreateWide(const boost::weak_ptr<CharInfo> &owner) {
    return new WormShooterBase(owner, kWideWormShooterType, kWideWormShooterLockonCount,
                               &s_weaponModelWide, &s_wormModelWide);
}

Weapon::Item *WormShooterBase::CreateItemWide() {
    return new Weapon::Item(&s_itemModelWide);
}

void WormShooterBase::PlayShotSoundAtWide(const Fn8040Matrix34 *matrix) {
    PlayShotSound(kWideWormShooterType, matrix, lbl_805EF980);
}

void WormShooterBase::InitializeBig() {
    printf("%s::Initialize\n", s_nameBig);
    fn_8006B50C(0x27, 0);
    fn_8006B50C(0x28, 0);
    fn_8006B50C(0x2B, 0);
    fn_8006B50C(0x2C, 0);
    fn_80051CC8(kBigWormShooterType);
    fn_8005B760(kBigWormShooterType);
}

void WormShooterBase::FinalizeBig() {
    printf("%s::Finalize\n", s_nameBig);
    fn_80051C80(kBigWormShooterType);
}

Weapon::WeaponBase *WormShooterBase::CreateBig(const boost::weak_ptr<CharInfo> &owner) {
    return new WormShooterBase(owner, kBigWormShooterType, kBigWormShooterLockonCount,
                               &s_weaponModelBig, &s_wormModelBig);
}

Weapon::Item *WormShooterBase::CreateItemBig() {
    return new Weapon::Item(&s_itemModelBig);
}

void WormShooterBase::PlayShotSoundAtBig(const Fn8040Matrix34 *matrix) {
    PlayShotSound(kBigWormShooterType, matrix, lbl_805EF980);
}

bool WormShooterBase::fn_8005C0DC() {
    return true;
}

} // namespace

/* The gadget type descriptor for "WormShooter" (USA (GUPE8P) 0x8054D094). */
GadgetTypeInfo lbl_8054D094 = {
    WormShooterBase::s_name,
    WormShooterBase::Initialize,
    WormShooterBase::Finalize,
    0,
    0,
    0x80,
    0xE9,
    4,
    0,
    0,
    0,
};

/* The weapon description of "WormShooter" (layout in WeaponItem.h).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * storing 1.0f and 5.0f in __sinit. Revisit when the original initializer is found. */
UnkWeaponDescription_8005B9D4 lbl_8054D0B8 = {
    WormShooterBase::s_name,
    WormShooterBase::Create,
    WormShooterBase::CreateItem,
    WormShooterBase::PlayShotSoundAt,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    WormShooterBase::s_ammo,
    1,
    0x2003,
    1.0f,
    1.0f,
    0.4f,
};

/* The gadget type descriptor for "WideWormShooter" (USA (GUPE8P) 0x8054D0E8). */
GadgetTypeInfo lbl_8054D0E8 = {
    WormShooterBase::s_nameWide,
    WormShooterBase::InitializeWide,
    WormShooterBase::FinalizeWide,
    0,
    0,
    0x80,
    0xEA,
    4,
    0,
    0,
    0,
};

/* The weapon description of "WideWormShooter" (same workaround as above). */
UnkWeaponDescription_8005B9D4 lbl_8054D10C = {
    WormShooterBase::s_nameWide,
    WormShooterBase::CreateWide,
    WormShooterBase::CreateItemWide,
    WormShooterBase::PlayShotSoundAtWide,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    WormShooterBase::s_ammoWide,
    1,
    0x2003,
    1.0f,
    1.0f,
    0.4f,
};

/* The gadget type descriptor for "BigWormShooter" (USA (GUPE8P) 0x8054D13C). */
GadgetTypeInfo lbl_8054D13C = {
    WormShooterBase::s_nameBig,
    WormShooterBase::InitializeBig,
    WormShooterBase::FinalizeBig,
    0,
    0,
    0x80,
    0xEB,
    4,
    0,
    0,
    0,
};

/* The weapon description of "BigWormShooter" (same workaround as above). */
UnkWeaponDescription_8005B9D4 lbl_8054D160 = {
    WormShooterBase::s_nameBig,
    WormShooterBase::CreateBig,
    WormShooterBase::CreateItemBig,
    WormShooterBase::PlayShotSoundAtBig,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    WormShooterBase::s_ammoBig,
    1,
    0x2003,
    1.0f,
    1.0f,
    0.4f,
};
