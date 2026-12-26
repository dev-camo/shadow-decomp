/* WormShooterBase (class name from RTTI, with Weapon::WeaponLockonBase as its only direct base):
 * the lock-on weapon of the three weapon kinds 0x15, 0x16 and 0x17, "WormShooter",
 * "WideWormShooter" and "BigWormShooter". The file name and the class's unnamed namespace come from
 * the RTTI name "@unnamed@WeaponWormShooter_cpp@::WormShooterBase". Besides its own model, the
 * weapon owns one worm model per lock-on target, which Update places at the frames of its model.
 * The names of the static and non-virtual methods and of the static members are inferred from the
 * code. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include <cstdio>
#include "Game/CharInfo.h"
#include "Game/GadgetTypeInfo.h"
/* Matching workaround: TNumEdit.h is included only for the RTTI records at the start of the
 * unit's .rodata/.data/.sdata (emitted by its stand-in inline functions); revisit when the
 * original TNumEdit debug registration is recovered. */
#include "Game/TNumEdit.h"
#include "Game/MetersToUnits.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/AudioManager.h"
#include "Game/WeaponModel.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponLockonBase.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_array.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace {

/* The weapon kind (also the bullet kind) and the number of lock-on targets of each of the three
 * weapons. */
const int kWormShooterKind = 0x15;
const int kWormShooterMaxTargets = 2;
const int kWideWormShooterKind = 0x16;
const int kWideWormShooterMaxTargets = 6;
const int kBigWormShooterKind = 0x17;
const int kBigWormShooterMaxTargets = 2;

class WormShooterBase : public Weapon::WeaponLockonBase {
  public:
    /* Builds the weapon's model from weaponModel and maxTargets worm models from wormModel,
     * passing each worm to fn_80063154, which reads the worm's first word unchecked (USA
     * (GUPE8P) 0x80063160), so every allocation must succeed. The destructor deletes the worms;
     * m_worms frees the pointer array. */
    WormShooterBase(const boost::weak_ptr<CharInfo> &owner, int kind, int maxTargets,
                    const UnkWeaponModelDesc_8006465C *weaponModel,
                    const UnkWeaponModelDesc_8006465C *wormModel);
    virtual ~WormShooterBase();
    /* Forwards field_0x1C unchecked after construction; requires a live model. */
    virtual void fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation);
    /* Advances the base lock-on weapon and the field_0x1C model by dt, updates lock-on tracking
     * from frame 0 with range fn_80051AC8(m_kind) and advances the lock-on timer. Then it
     * passes the worms already fired (the first field_0x40) to fn_80063154, places the next ones
     * up to GetTargetCount() at frames i + 1 of the model (starting at field_0x40 + 1, so above
     * frame 1 once worms were fired) and passes them to fn_80063130, and passes the rest up to
     * GetMaxTargets() to fn_80063154. Each of the three bounds (field_0x40, GetTargetCount() and
     * GetMaxTargets()) must be within the lock-on count the worms were built for; none is
     * checked, and the first two are used even when they exceed GetMaxTargets(). */
    virtual void Update(float dt);
    /* Overrides WeaponBase::fn_8005C0DC (which returns false) to return true. */
    virtual bool fn_8005C0DC();
    /* Plays lock-on sound 0x2020 (requiring a live sound manager from
     * AudioManager::Instance()). */
    virtual void OnLockon();
    /* Fires the worm at frame (frameIndex + 1) of the model, counts it as fired, plays the shot
     * sound and advances the lock-on shot state; returns the time to the next shot. Requires a
     * live field_0x1C model with a usable frame 0: WeaponModel::GetFrameMatrix calls
     * UnkModel_8006465C::GetFrameMatrix, whose signed test (USA (GUPE8P) 0x80064150) sends an
     * index at or above the frame count to frame 0, while a negative index is not caught.
     * frameIndex + 1 becomes field_0x40, the next update's first loop bound, so it must not
     * exceed the lock-on count. */
    virtual float OnFire(const boost::shared_ptr<Weapon::LockonTarget> &target, int frameIndex);

    static Weapon::WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItem();
    static void Finalize();
    static void Initialize();
    static void PlayShotSoundAt(const Matrix34 *matrix);

    static Weapon::WeaponBase *CreateWide(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItemWide();
    static void FinalizeWide();
    static void InitializeWide();
    static void PlayShotSoundAtWide(const Matrix34 *matrix);

    static Weapon::WeaponBase *CreateBig(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItemBig();
    static void FinalizeBig();
    static void InitializeBig();
    static void PlayShotSoundAtBig(const Matrix34 *matrix);

    /* Plays sound 0x2021 at matrix's translation (requiring a non-null matrix and a live sound
     * manager from AudioManager::Instance()). kind and owner are not
     * used. */
    static void PlayShotSound(int kind, const Matrix34 *matrix,
                              const boost::weak_ptr<CharInfo> &owner);

    static const char *s_name;
    static int s_ammo;
    static const char *s_nameWide;
    static int s_ammoWide;
    static const char *s_nameBig;
    static int s_ammoBig;

    /* One worm model per lock-on target (GetMaxTargets() of them). */
    /* 0x3C */ boost::scoped_array<WeaponModel *> m_worms;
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

WormShooterBase::WormShooterBase(const boost::weak_ptr<CharInfo> &owner, int kind, int maxTargets,
                                 const UnkWeaponModelDesc_8006465C *weaponModel,
                                 const UnkWeaponModelDesc_8006465C *wormModel)
    : Weapon::WeaponLockonBase(owner, maxTargets, kind) {
    field_0x1C = new WeaponModel(owner, weaponModel);
    m_worms.reset(new WeaponModel *[maxTargets]);
    for (int i = 0; i < maxTargets; i++) {
        WeaponModel *worm = new WeaponModel(owner, wormModel);
        worm->fn_80063154();
        m_worms[i] = worm;
    }
    field_0x40 = 0;
}

WormShooterBase::~WormShooterBase() {
    delete field_0x1C;
    int count = GetMaxTargets();
    for (int i = 0; i < count; i++) {
        delete m_worms[i];
        m_worms[i] = 0;
    }
}

void WormShooterBase::fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation) {
    WeaponLockonBase::fn_8005CFF0(position, rotation);
    field_0x1C->fn_800632E8(position, rotation);
}

void WormShooterBase::Update(float dt) {
    WeaponLockonBase::UpdateLockon(dt);
    field_0x1C->fn_800632A0(dt);
    SetSearchRay(field_0x1C->GetFrameMatrix(0), fn_80051AC8(m_kind));
    TickLockon(dt);

    int ready = GetTargetCount();
    if (ready == 0) {
        field_0x40 = 0;
    }
    int i;
    for (i = 0; i < field_0x40; i++) {
        m_worms[i]->fn_80063154();
    }
    for (; i < ready; i++) {
        Matrix34 *matrix = field_0x1C->GetFrameMatrix(i + 1);
        m_worms[i]->fn_800632C4(matrix);
        m_worms[i]->fn_80063130();
    }
    int count = GetMaxTargets();
    for (; i < count; i++) {
        m_worms[i]->fn_80063154();
    }
}

float WormShooterBase::OnFire(const boost::shared_ptr<Weapon::LockonTarget> &target,
                              int frameIndex) {
    Matrix34 *matrix = field_0x1C->GetFrameMatrix(frameIndex + 1);
    field_0x40 = frameIndex + 1;
    fn_80051C34(m_kind, fn_800690E4(this, matrix, target));
    PlayShotSound(m_kind, matrix, GetOwner());
    AddFiredCount(1);
    return 0.25f;
}

void WormShooterBase::OnLockon() {
    AudioManager::Instance()->Play(0x2020, 0, 0);
}

void WormShooterBase::PlayShotSound(int kind, const Matrix34 *matrix,
                                    const boost::weak_ptr<CharInfo> &owner) {
    (void)kind;
    (void)owner;
    /* GetTranslation only reads matrix's translation column (USA 0x8040FB08). */
    Vector3 position(GetTranslation(const_cast<Matrix34 *>(matrix)));
    AudioManager::Instance()->Play(0x2021, &position, 0, SE_OPTION_POSITION);
}

void WormShooterBase::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(0x23, REQUEST_FILE);
    RequestResourceByIndex(0x24, REQUEST_FILE);
    RequestResourceByIndex(0x29, REQUEST_FILE);
    RequestResourceByIndex(0x2D, REQUEST_FILE);
    fn_80051CC8(kWormShooterKind);
    fn_8005B760(kWormShooterKind);
}

void WormShooterBase::Finalize() {
    printf("%s::Finalize\n", s_name);
    fn_80051C80(kWormShooterKind);
}

Weapon::WeaponBase *WormShooterBase::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new WormShooterBase(owner, kWormShooterKind, kWormShooterMaxTargets, &s_weaponModel,
                               &s_wormModel);
}

Weapon::Item *WormShooterBase::CreateItem() {
    return new Weapon::Item(&s_itemModel);
}

void WormShooterBase::PlayShotSoundAt(const Matrix34 *matrix) {
    PlayShotSound(kWormShooterKind, matrix, lbl_805EF980);
}

void WormShooterBase::InitializeWide() {
    printf("%s::Initialize\n", s_nameWide);
    RequestResourceByIndex(0x25, REQUEST_FILE);
    RequestResourceByIndex(0x26, REQUEST_FILE);
    RequestResourceByIndex(0x2A, REQUEST_FILE);
    RequestResourceByIndex(0x2D, REQUEST_FILE);
    fn_80051CC8(kWideWormShooterKind);
    fn_8005B760(kWideWormShooterKind);
}

void WormShooterBase::FinalizeWide() {
    printf("%s::Finalize\n", s_nameWide);
    fn_80051C80(kWideWormShooterKind);
}

Weapon::WeaponBase *WormShooterBase::CreateWide(const boost::weak_ptr<CharInfo> &owner) {
    return new WormShooterBase(owner, kWideWormShooterKind, kWideWormShooterMaxTargets,
                               &s_weaponModelWide, &s_wormModelWide);
}

Weapon::Item *WormShooterBase::CreateItemWide() {
    return new Weapon::Item(&s_itemModelWide);
}

void WormShooterBase::PlayShotSoundAtWide(const Matrix34 *matrix) {
    PlayShotSound(kWideWormShooterKind, matrix, lbl_805EF980);
}

void WormShooterBase::InitializeBig() {
    printf("%s::Initialize\n", s_nameBig);
    RequestResourceByIndex(0x27, REQUEST_FILE);
    RequestResourceByIndex(0x28, REQUEST_FILE);
    RequestResourceByIndex(0x2B, REQUEST_FILE);
    RequestResourceByIndex(0x2C, REQUEST_FILE);
    fn_80051CC8(kBigWormShooterKind);
    fn_8005B760(kBigWormShooterKind);
}

void WormShooterBase::FinalizeBig() {
    printf("%s::Finalize\n", s_nameBig);
    fn_80051C80(kBigWormShooterKind);
}

Weapon::WeaponBase *WormShooterBase::CreateBig(const boost::weak_ptr<CharInfo> &owner) {
    return new WormShooterBase(owner, kBigWormShooterKind, kBigWormShooterMaxTargets,
                               &s_weaponModelBig, &s_wormModelBig);
}

Weapon::Item *WormShooterBase::CreateItemBig() {
    return new Weapon::Item(&s_itemModelBig);
}

void WormShooterBase::PlayShotSoundAtBig(const Matrix34 *matrix) {
    PlayShotSound(kBigWormShooterKind, matrix, lbl_805EF980);
}

bool WormShooterBase::fn_8005C0DC() {
    return true;
}

} // namespace

/* The gadget type descriptor for "WormShooter" (USA (GUPE8P) 0x8054D094). */
GadgetTypeInfo g_wormShooterGadgetTypeInfo = {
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

/* The weapon description of "WormShooter" (layout in WeaponItem.h). */
UnkWeaponDescription_8005B9D4 g_wormShooterDescription = {
    WormShooterBase::s_name,
    WormShooterBase::Create,
    WormShooterBase::CreateItem,
    WormShooterBase::PlayShotSoundAt,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    WormShooterBase::s_ammo,
    1,
    0x2003,
    1.0f,
    1.0f,
    0.4f,
};

/* The gadget type descriptor for "WideWormShooter" (USA (GUPE8P) 0x8054D0E8). */
GadgetTypeInfo g_wideWormShooterGadgetTypeInfo = {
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

/* The weapon description of "WideWormShooter". */
UnkWeaponDescription_8005B9D4 g_wideWormShooterDescription = {
    WormShooterBase::s_nameWide,
    WormShooterBase::CreateWide,
    WormShooterBase::CreateItemWide,
    WormShooterBase::PlayShotSoundAtWide,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    WormShooterBase::s_ammoWide,
    1,
    0x2003,
    1.0f,
    1.0f,
    0.4f,
};

/* The gadget type descriptor for "BigWormShooter" (USA (GUPE8P) 0x8054D13C). */
GadgetTypeInfo g_bigWormShooterGadgetTypeInfo = {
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

/* The weapon description of "BigWormShooter". */
UnkWeaponDescription_8005B9D4 g_bigWormShooterDescription = {
    WormShooterBase::s_nameBig,
    WormShooterBase::CreateBig,
    WormShooterBase::CreateItemBig,
    WormShooterBase::PlayShotSoundAtBig,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    WormShooterBase::s_ammoBig,
    1,
    0x2003,
    1.0f,
    1.0f,
    0.4f,
};
