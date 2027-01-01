/* Weapon::RocketLauncher (class name from RTTI, with Weapon::WeaponLockonBase as its only direct
 * base): lock-on rocket launcher shared by RocketLauncher4 (4 targets) and RocketLauncher8 (8
 * targets). File name inferred from the class. The names of the static and non-virtual methods are
 * inferred from the code. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include <cstdio>
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Weapon/WeaponFile.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Weapon/WeaponItem.h"
#include "Game/Weapon/WeaponLockonBase.h"
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Weapon/WeaponUtility.h"
#include "Game/Math/Geometry.h"
#include "Game/Sound/SoundId.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

/* The numbers of targets that RocketLauncher4 and RocketLauncher8 can lock on to. */
static const int kRocketLauncher4MaxTargets = 4;
static const int kRocketLauncher8MaxTargets = 8;

/* Non-const static shot interval stored in .sdata (0.25f; name inferred). */
static float s_shotInterval = 0.25f;

class RocketLauncher : public WeaponLockonBase {
  public:
    RocketLauncher(const boost::weak_ptr<CharInfo> &owner, int maxTargets, Kind::Id kind,
                   const WeaponModelDesc *modelDesc);
    virtual ~RocketLauncher();
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* Also advances the model. The targets are searched from its frame 1, within the range of the
     * bullet. */
    virtual void Update(float dt);
    virtual bool IsAlwaysAimed();
    virtual void OnLockon();
    /* Fires a rocket from the model's frame shotIndex + 2 and plays the effects of the shot and of
     * the backblast. Returns s_shotInterval. */
    virtual float OnFire(const boost::shared_ptr<LockonTarget> &target, int shotIndex);

    static WeaponBase *Create4(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem4();
    static void Finalize4();
    static void Initialize4();

    static WeaponBase *Create8(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem8();
    static void Finalize8();
    static void Initialize8();

    /* Plays the sound and the effect of a shot at matrix, which must not be null. */
    static void PlayShotEffects(Kind::Id kind, const Matrix34 *matrix,
                                const boost::weak_ptr<CharInfo> &owner);
    /* Calls PlayShotEffects for Kind::RocketLauncher4 without an owner (same matrix and
     * sound-manager preconditions). */
    static void PlayShotEffectsAt(const Matrix34 *matrix);

    /* Starts the model's motion 0 and plays the effect of the backblast at its frame 0. */
    void PlayBackblastEffects();

    static const char *s_name4;
    static int s_ammo4;
    static const char *s_name8;
    static int s_ammo8;
};
CHECK_SIZEOF_GC(Weapon::RocketLauncher, 0x3C);
CHECK_SIZEOF_PS2(Weapon::RocketLauncher, 0x50);

const char *RocketLauncher::s_name4 = "RocketLauncher4";
int RocketLauncher::s_ammo4 = 12;

static const WeaponModelPartDesc s_weaponParts4[2] = {
    {-1, 0x2328, WeaponFile::GUNLOCKON01_DFF, -1, 0, 0},
    {0x233C, -1, WeaponFile::GUNLOCKON01SCOPE_DFF, -1, 0, 0},
};

static const int s_weaponNodeIds4[6] = {0x2332, 0x2346, 0x2329, 0x232A, 0x232B, 0x232C};

static const WeaponModelDesc s_weaponModel4 = {s_weaponParts4, 2, s_weaponNodeIds4, 6};

static const WeaponModelPartDesc s_itemParts4[2] = {
    {-1, 0x801, WeaponFile::GUNLOCKON01_DFF, -1, 0, 0},
    {0x233C, -1, WeaponFile::GUNLOCKON01SCOPE_DFF, -1, 0, 0},
};

static const int s_itemNodeIds4[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel4 = {s_itemParts4, 2, s_itemNodeIds4, 2};

/* inline: the original has no out-of-line constructor; Create4 and Create8 expand it. */
inline RocketLauncher::RocketLauncher(const boost::weak_ptr<CharInfo> &owner, int maxTargets,
                                      Kind::Id kind, const WeaponModelDesc *modelDesc)
    : WeaponLockonBase(owner, maxTargets, kind) {
    m_model = new WeaponModel(owner, modelDesc);
}

RocketLauncher::~RocketLauncher() {
    delete m_model;
}

void RocketLauncher::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    WeaponLockonBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
}

void RocketLauncher::Update(float dt) {
    WeaponLockonBase::UpdateLockon(dt);
    m_model->Update(dt);
    SetSearchRay(m_model->GetFrameMatrix(1), Bullet::GetRange(m_kind));
    TickLockon(dt);
}

float RocketLauncher::OnFire(const boost::shared_ptr<LockonTarget> &target, int shotIndex) {
    Matrix34 *matrix = m_model->GetFrameMatrix(shotIndex + 2);
    Bullet::Create(m_kind, MakeBulletParam(this, matrix, target));
    PlayBackblastEffects();
    PlayShotEffects(m_kind, matrix, GetOwner());
    AddFiredCount(1);
    return s_shotInterval;
}

void RocketLauncher::OnLockon() {
    AudioManager::Instance()->Play(SE_WV29_GUNLOCKON, 0, 0);
}

void RocketLauncher::PlayShotEffects(Kind::Id kind, const Matrix34 *matrix,
                                     const boost::weak_ptr<CharInfo> &owner) {
    (void)kind;
    Vector3 position = GetTranslation(matrix);
    AudioManager::Instance()->Play(SE_WV30_GUNLOFIRE, &position, 0, SE_OPTION_POSITION);
    PlayEffect(matrix, COMMON_EFFECT_GUN_MSL_A, owner);
}

void RocketLauncher::PlayBackblastEffects() {
    m_model->SetMotion(0);
    PlayEffect(m_model->GetFrameMatrix(0), COMMON_EFFECT_GUN_MSL_B, m_owner);
}

void RocketLauncher::Initialize4() {
    printf("%s::Initialize\n", s_name4);
    RequestResourceByIndex(WeaponFile::GUNLOCKON01_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::GUNLOCKON01SCOPE_DFF, REQUEST_FILE);
    Bullet::Initialize(Kind::RocketLauncher4);
    SetAvailable(Kind::RocketLauncher4);
}

void RocketLauncher::Finalize4() {
    printf("%s::Finalize\n", s_name4);
    Bullet::Finalize(Kind::RocketLauncher4);
}

WeaponBase *RocketLauncher::Create4(const boost::weak_ptr<CharInfo> &owner) {
    return new RocketLauncher(owner, kRocketLauncher4MaxTargets, Kind::RocketLauncher4,
                              &s_weaponModel4);
}

Item *RocketLauncher::CreateItem4() {
    return new Item(&s_itemModel4);
}

void RocketLauncher::PlayShotEffectsAt(const Matrix34 *matrix) {
    PlayShotEffects(Kind::RocketLauncher4, matrix, g_noCharInfo);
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

Weapon::Description g_rocketLauncher4Description = {
    Weapon::RocketLauncher::s_name4,
    Weapon::RocketLauncher::Create4,
    Weapon::RocketLauncher::CreateItem4,
    Weapon::RocketLauncher::PlayShotEffectsAt,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    Weapon::RocketLauncher::s_ammo4,
    1,
    SE_WV02_GETWEAPON3,
    1.0f,
    1.0f,
    0.4f,
};

namespace Weapon {

const char *RocketLauncher::s_name8 = "RocketLauncher8";
int RocketLauncher::s_ammo8 = 24;

static const WeaponModelPartDesc s_weaponParts8[2] = {
    {-1, 0x2328, WeaponFile::GUNLOCKON02_DFF, -1, 0, 0},
    {0x233C, -1, WeaponFile::GUNLOCKON02SCOPE_DFF, -1, 0, 0},
};

static const int s_weaponNodeIds8[10] = {
    0x2332, 0x2346, 0x2329, 0x232A, 0x232B, 0x232C, 0x232D, 0x232E, 0x232F, 0x2330,
};

static const WeaponModelDesc s_weaponModel8 = {s_weaponParts8, 2, s_weaponNodeIds8, 10};

static const WeaponModelPartDesc s_itemParts8[2] = {
    {-1, 0x801, WeaponFile::GUNLOCKON02_DFF, -1, 0, 0},
    {0x233C, -1, WeaponFile::GUNLOCKON02SCOPE_DFF, -1, 0, 0},
};

static const int s_itemNodeIds8[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel8 = {s_itemParts8, 2, s_itemNodeIds8, 2};

void RocketLauncher::Initialize8() {
    printf("%s::Initialize\n", s_name8);
    RequestResourceByIndex(WeaponFile::GUNLOCKON02_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::GUNLOCKON02SCOPE_DFF, REQUEST_FILE);
    Bullet::Initialize(Kind::RocketLauncher8);
    SetAvailable(Kind::RocketLauncher8);
}

void RocketLauncher::Finalize8() {
    printf("%s::Finalize\n", s_name8);
    Bullet::Finalize(Kind::RocketLauncher8);
}

WeaponBase *RocketLauncher::Create8(const boost::weak_ptr<CharInfo> &owner) {
    return new RocketLauncher(owner, kRocketLauncher8MaxTargets, Kind::RocketLauncher8,
                              &s_weaponModel8);
}

Item *RocketLauncher::CreateItem8() {
    return new Item(&s_itemModel8);
}

bool RocketLauncher::IsAlwaysAimed() {
    return true;
}

} // namespace Weapon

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

Weapon::Description g_rocketLauncher8Description = {
    Weapon::RocketLauncher::s_name8,
    Weapon::RocketLauncher::Create8,
    Weapon::RocketLauncher::CreateItem8,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    Weapon::RocketLauncher::s_ammo8,
    1,
    SE_WV02_GETWEAPON3,
    1.0f,
    1.0f,
    0.4f,
};
