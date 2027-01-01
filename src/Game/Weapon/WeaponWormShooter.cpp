/* WormShooterBase (class name from RTTI, with Weapon::WeaponLockonBase as its only direct base):
 * the lock-on weapon of the three weapon kinds WormShooter, WideWormShooter and BigWormShooter. The
 * file name and the class's unnamed namespace come from the RTTI name
 * "@unnamed@WeaponWormShooter_cpp@::WormShooterBase". Besides its own model, the weapon owns one
 * worm model per lock-on target, which Update places at the frames of its model. The names of the
 * static and non-virtual methods and of the static members are inferred from the code. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Weapon/WeaponFile.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Weapon/WeaponItem.h"
#include "Game/Weapon/WeaponLockonBase.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Weapon/WeaponUtility.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_array.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace {

/* The number of targets that each of the three weapons can lock on to. */
const int kWormShooterMaxTargets = 2;
const int kWideWormShooterMaxTargets = 6;
const int kBigWormShooterMaxTargets = 2;

class WormShooterBase : public Weapon::WeaponLockonBase {
  public:
    /* Builds the weapon's model from weaponModel and maxTargets worm models from wormModel, which
     * it hides. The worms are used without a test, so every allocation must succeed. The destructor
     * deletes the worms; m_worms frees the pointer array. */
    WormShooterBase(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id kind, int maxTargets,
                    const WeaponModelDesc *weaponModel, const WeaponModelDesc *wormModel);
    virtual ~WormShooterBase();
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* Also advances the model. The targets are searched from its frame 0, within the range of the
     * bullet. A worm is shown for every target that has not been shot at yet: the one with the
     * index i at frame i + 1. The other worms are hidden. */
    virtual void Update(float dt);
    virtual bool IsAlwaysAimed();
    virtual void OnLockon();
    /* Fires the worm at frame shotIndex + 1 of the model (at the first frame when the model has no
     * such frame) and returns the seconds until the next shot, 0.25. */
    virtual float OnFire(const boost::shared_ptr<Weapon::LockonTarget> &target, int shotIndex);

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

    /* Plays the sound of a shot at the position of matrix. kind and owner are not used. */
    static void PlayShotSound(Weapon::Kind::Id kind, const Matrix34 *matrix,
                              const boost::weak_ptr<CharInfo> &owner);

    static const char *s_name;
    static int s_ammo;
    static const char *s_nameWide;
    static int s_ammoWide;
    static const char *s_nameBig;
    static int s_ammoBig;

    /* One worm model per lock-on target (GetMaxTargets() of them). */
    /* 0x3C */ boost::scoped_array<WeaponModel *> m_worms;
    /* The number of worms fired at the present targets (shotIndex + 1 of the last shot). */
    /* 0x40 */ int m_firedWorms;
};
CHECK_SIZEOF_GC(WormShooterBase, 0x44);
CHECK_SIZEOF_PS2(WormShooterBase, 0x60);
CHECK_OFFSETOF_GC(WormShooterBase, m_worms, 0x3C);
CHECK_OFFSETOF_GC(WormShooterBase, m_firedWorms, 0x40);

const char *WormShooterBase::s_name = "WormShooter";
int WormShooterBase::s_ammo = 6;

const WeaponModelPartDesc s_wormParts[1] = {
    {-1, -1, WeaponFile::BKWSPARTSS_DFF, -1, 0, 0},
};

const WeaponModelDesc s_wormModel = {s_wormParts, 1, 0, 0};

const WeaponModelPartDesc s_weaponParts[3] = {
    {-1, 0x2328, WeaponFile::BKWSHOOTER2_DFF, -1, 0, 0},
    {0x238C, -1, WeaponFile::BKWHOOTER2LIGHTA_DFF, -1, 0, 0},
    {0x238C, -1, WeaponFile::BKWHOOTER2LIGHTB_DFF, -1, 0, 0},
};

const int s_weaponNodeIds[3] = {0x2329, 0x2329, 0x232A};

const WeaponModelDesc s_weaponModel = {s_weaponParts, 3, s_weaponNodeIds, 3};

const WeaponModelPartDesc s_itemParts[3] = {
    {-1, 0x801, WeaponFile::BKWSHOOTER2_DFF, -1, 0, 0},
    {0x238C, -1, WeaponFile::BKWHOOTER2LIGHTA_DFF, -1, 0, 0},
    {0x238C, -1, WeaponFile::BKWHOOTER2LIGHTB_DFF, -1, 0, 0},
};

const int s_itemNodeIds[2] = {0x2328, 0x801};

const WeaponModelDesc s_itemModel = {s_itemParts, 3, s_itemNodeIds, 2};

WormShooterBase::WormShooterBase(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id kind,
                                 int maxTargets, const WeaponModelDesc *weaponModel,
                                 const WeaponModelDesc *wormModel)
    : Weapon::WeaponLockonBase(owner, maxTargets, kind) {
    m_model = new WeaponModel(owner, weaponModel);
    m_worms.reset(new WeaponModel *[maxTargets]);
    for (int i = 0; i < maxTargets; i++) {
        WeaponModel *worm = new WeaponModel(owner, wormModel);
        worm->Hide();
        m_worms[i] = worm;
    }
    m_firedWorms = 0;
}

WormShooterBase::~WormShooterBase() {
    delete m_model;
    int count = GetMaxTargets();
    for (int i = 0; i < count; i++) {
        delete m_worms[i];
        m_worms[i] = 0;
    }
}

void WormShooterBase::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    WeaponLockonBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
}

void WormShooterBase::Update(float dt) {
    WeaponLockonBase::UpdateLockon(dt);
    m_model->Update(dt);
    SetSearchRay(m_model->GetFrameMatrix(0), Weapon::Bullet::GetRange(m_kind));
    TickLockon(dt);

    int ready = GetTargetCount();
    if (ready == 0) {
        m_firedWorms = 0;
    }
    int i;
    for (i = 0; i < m_firedWorms; i++) {
        m_worms[i]->Hide();
    }
    for (; i < ready; i++) {
        Matrix34 *matrix = m_model->GetFrameMatrix(i + 1);
        m_worms[i]->SetMatrix(matrix);
        m_worms[i]->Show();
    }
    int count = GetMaxTargets();
    for (; i < count; i++) {
        m_worms[i]->Hide();
    }
}

float WormShooterBase::OnFire(const boost::shared_ptr<Weapon::LockonTarget> &target,
                              int shotIndex) {
    Matrix34 *matrix = m_model->GetFrameMatrix(shotIndex + 1);
    m_firedWorms = shotIndex + 1;
    Weapon::Bullet::Create(m_kind, Weapon::MakeBulletParam(this, matrix, target));
    PlayShotSound(m_kind, matrix, GetOwner());
    AddFiredCount(1);
    return 0.25f;
}

void WormShooterBase::OnLockon() {
    AudioManager::Instance()->Play(SE_WV32_BKLOCKON, 0, 0);
}

void WormShooterBase::PlayShotSound(Weapon::Kind::Id kind, const Matrix34 *matrix,
                                    const boost::weak_ptr<CharInfo> &owner) {
    (void)kind;
    (void)owner;
    Vector3 position(GetTranslation(matrix));
    AudioManager::Instance()->Play(SE_WV33_BKLOFIRE, &position, 0, SE_OPTION_POSITION);
}

void WormShooterBase::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::BKWHOOTER2LIGHTA_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKWHOOTER2LIGHTB_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKWSHOOTER2_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKWSPARTSS_DFF, REQUEST_FILE);
    Weapon::Bullet::Initialize(Weapon::Kind::WormShooter);
    Weapon::SetAvailable(Weapon::Kind::WormShooter);
}

void WormShooterBase::Finalize() {
    printf("%s::Finalize\n", s_name);
    Weapon::Bullet::Finalize(Weapon::Kind::WormShooter);
}

Weapon::WeaponBase *WormShooterBase::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new WormShooterBase(owner, Weapon::Kind::WormShooter, kWormShooterMaxTargets,
                               &s_weaponModel, &s_wormModel);
}

Weapon::Item *WormShooterBase::CreateItem() {
    return new Weapon::Item(&s_itemModel);
}

void WormShooterBase::PlayShotSoundAt(const Matrix34 *matrix) {
    PlayShotSound(Weapon::Kind::WormShooter, matrix, g_noCharInfo);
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

Weapon::Description g_wormShooterDescription = {
    WormShooterBase::s_name,
    WormShooterBase::Create,
    WormShooterBase::CreateItem,
    WormShooterBase::PlayShotSoundAt,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    WormShooterBase::s_ammo,
    1,
    SE_WV03_GETWEAPON4,
    1.0f,
    1.0f,
    0.4f,
};

namespace {

const char *WormShooterBase::s_nameWide = "WideWormShooter";
int WormShooterBase::s_ammoWide = 0x12;

const WeaponModelPartDesc s_wormPartsWide[1] = {
    {-1, -1, WeaponFile::BKWSPARTSS_DFF, -1, 0, 0},
};

const WeaponModelDesc s_wormModelWide = {s_wormPartsWide, 1, 0, 0};

const WeaponModelPartDesc s_weaponPartsWide[3] = {
    {-1, 0x2328, WeaponFile::BKWSHOOTER6_DFF, -1, 0, 0},
    {0x238C, -1, WeaponFile::BKWHOOTER6LIGHTA_DFF, -1, 0, 0},
    {0x238C, -1, WeaponFile::BKWHOOTER6LIGHTB_DFF, -1, 0, 0},
};

const int s_weaponNodeIdsWide[7] = {0x2329, 0x2329, 0x232A, 0x232B, 0x232C, 0x232D, 0x232E};

const WeaponModelDesc s_weaponModelWide = {s_weaponPartsWide, 3, s_weaponNodeIdsWide, 7};

const WeaponModelPartDesc s_itemPartsWide[3] = {
    {-1, 0x801, WeaponFile::BKWSHOOTER6_DFF, -1, 0, 0},
    {0x238C, -1, WeaponFile::BKWHOOTER6LIGHTA_DFF, -1, 0, 0},
    {0x238C, -1, WeaponFile::BKWHOOTER6LIGHTB_DFF, -1, 0, 0},
};

const int s_itemNodeIdsWide[2] = {0x2328, 0x801};

const WeaponModelDesc s_itemModelWide = {s_itemPartsWide, 3, s_itemNodeIdsWide, 2};

void WormShooterBase::InitializeWide() {
    printf("%s::Initialize\n", s_nameWide);
    RequestResourceByIndex(WeaponFile::BKWHOOTER6LIGHTA_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKWHOOTER6LIGHTB_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKWSHOOTER6_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKWSPARTSS_DFF, REQUEST_FILE);
    Weapon::Bullet::Initialize(Weapon::Kind::WideWormShooter);
    Weapon::SetAvailable(Weapon::Kind::WideWormShooter);
}

void WormShooterBase::FinalizeWide() {
    printf("%s::Finalize\n", s_nameWide);
    Weapon::Bullet::Finalize(Weapon::Kind::WideWormShooter);
}

Weapon::WeaponBase *WormShooterBase::CreateWide(const boost::weak_ptr<CharInfo> &owner) {
    return new WormShooterBase(owner, Weapon::Kind::WideWormShooter, kWideWormShooterMaxTargets,
                               &s_weaponModelWide, &s_wormModelWide);
}

Weapon::Item *WormShooterBase::CreateItemWide() {
    return new Weapon::Item(&s_itemModelWide);
}

void WormShooterBase::PlayShotSoundAtWide(const Matrix34 *matrix) {
    PlayShotSound(Weapon::Kind::WideWormShooter, matrix, g_noCharInfo);
}

} // namespace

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

Weapon::Description g_wideWormShooterDescription = {
    WormShooterBase::s_nameWide,
    WormShooterBase::CreateWide,
    WormShooterBase::CreateItemWide,
    WormShooterBase::PlayShotSoundAtWide,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    WormShooterBase::s_ammoWide,
    1,
    SE_WV03_GETWEAPON4,
    1.0f,
    1.0f,
    0.4f,
};

namespace {

const char *WormShooterBase::s_nameBig = "BigWormShooter";
int WormShooterBase::s_ammoBig = 8;

const WeaponModelPartDesc s_wormPartsBig[1] = {
    {-1, -1, WeaponFile::BKWSPARTSL_DFF, -1, 0, 0},
};

const WeaponModelDesc s_wormModelBig = {s_wormPartsBig, 1, 0, 0};

const WeaponModelPartDesc s_weaponPartsBig[3] = {
    {-1, 0x2328, WeaponFile::BKWSHOOTERB_DFF, -1, 0, 0},
    {0x238C, -1, WeaponFile::BKWHOOTERBLIGHTA_DFF, -1, 0, 0},
    {0x238C, -1, WeaponFile::BKWHOOTERBLIGHTB_DFF, -1, 0, 0},
};

const int s_weaponNodeIdsBig[3] = {0x2329, 0x2329, 0x232A};

const WeaponModelDesc s_weaponModelBig = {s_weaponPartsBig, 3, s_weaponNodeIdsBig, 3};

const WeaponModelPartDesc s_itemPartsBig[3] = {
    {-1, 0x801, WeaponFile::BKWSHOOTERB_DFF, -1, 0, 0},
    {0x238C, -1, WeaponFile::BKWHOOTERBLIGHTA_DFF, -1, 0, 0},
    {0x238C, -1, WeaponFile::BKWHOOTERBLIGHTB_DFF, -1, 0, 0},
};

const int s_itemNodeIdsBig[2] = {0x2328, 0x801};

const WeaponModelDesc s_itemModelBig = {s_itemPartsBig, 3, s_itemNodeIdsBig, 2};

void WormShooterBase::InitializeBig() {
    printf("%s::Initialize\n", s_nameBig);
    RequestResourceByIndex(WeaponFile::BKWHOOTERBLIGHTA_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKWHOOTERBLIGHTB_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKWSHOOTERB_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKWSPARTSL_DFF, REQUEST_FILE);
    Weapon::Bullet::Initialize(Weapon::Kind::BigWormShooter);
    Weapon::SetAvailable(Weapon::Kind::BigWormShooter);
}

void WormShooterBase::FinalizeBig() {
    printf("%s::Finalize\n", s_nameBig);
    Weapon::Bullet::Finalize(Weapon::Kind::BigWormShooter);
}

Weapon::WeaponBase *WormShooterBase::CreateBig(const boost::weak_ptr<CharInfo> &owner) {
    return new WormShooterBase(owner, Weapon::Kind::BigWormShooter, kBigWormShooterMaxTargets,
                               &s_weaponModelBig, &s_wormModelBig);
}

Weapon::Item *WormShooterBase::CreateItemBig() {
    return new Weapon::Item(&s_itemModelBig);
}

void WormShooterBase::PlayShotSoundAtBig(const Matrix34 *matrix) {
    PlayShotSound(Weapon::Kind::BigWormShooter, matrix, g_noCharInfo);
}

bool WormShooterBase::IsAlwaysAimed() {
    return true;
}

} // namespace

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

Weapon::Description g_bigWormShooterDescription = {
    WormShooterBase::s_nameBig,
    WormShooterBase::CreateBig,
    WormShooterBase::CreateItemBig,
    WormShooterBase::PlayShotSoundAtBig,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    WormShooterBase::s_ammoBig,
    1,
    SE_WV03_GETWEAPON4,
    1.0f,
    1.0f,
    0.4f,
};
