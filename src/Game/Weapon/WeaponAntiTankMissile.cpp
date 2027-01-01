/* Weapon::AntiTankMissile (class name from RTTI, with Weapon::WeaponLockonBase as its only direct
 * base): a lock-on weapon (Kind::AntiTankMissile) for one target. File name inferred from the
 * class. The names of the static and non-virtual methods are inferred from the code. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/CommonEffectId.h"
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

/* The number of targets that the AntiTankMissile can lock on to. */
static const int kAntiTankMissileMaxTargets = 1;

class AntiTankMissile : public WeaponLockonBase {
  public:
    AntiTankMissile(const boost::weak_ptr<CharInfo> &owner);
    virtual ~AntiTankMissile();
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* Also advances the model. The targets are searched from its frame 1, within the range of the
     * bullet. */
    virtual void Update(float dt);
    virtual bool IsAlwaysAimed();
    virtual void OnLockon();
    /* Fires a missile from the model's frame 2, whatever shotIndex is, and plays the effects of a
     * shot. */
    virtual float OnFire(const boost::shared_ptr<LockonTarget> &target, int shotIndex);

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    /* Plays the sound and the effects of a shot at the model's frames. */
    void PlayShotEffects();

    static const char *s_name;
};
CHECK_SIZEOF_GC(Weapon::AntiTankMissile, 0x3C);
CHECK_SIZEOF_PS2(Weapon::AntiTankMissile, 0x50);

const char *AntiTankMissile::s_name = "AntiTankMissile";

static const WeaponModelPartDesc s_weaponParts[2] = {
    {-1, 0x2328, WeaponFile::GUNLOCKON00_DFF, -1, 0, 0},
    {0x233C, -1, WeaponFile::GUNLOCKON00SCOPE_DFF, -1, 0, 0},
};

static const int s_weaponNodeIds[3] = {0x2332, 0x2346, 0x2329};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 2, s_weaponNodeIds, 3};

static const WeaponModelPartDesc s_itemParts[2] = {
    {-1, 0x801, WeaponFile::GUNLOCKON00_DFF, -1, 0, 0},
    {0x233C, -1, WeaponFile::GUNLOCKON00SCOPE_DFF, -1, 0, 0},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 2, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline AntiTankMissile::AntiTankMissile(const boost::weak_ptr<CharInfo> &owner)
    : WeaponLockonBase(owner, kAntiTankMissileMaxTargets, Kind::AntiTankMissile) {
    m_model = new WeaponModel(owner, &s_weaponModel);
}

void AntiTankMissile::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::GUNLOCKON00_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::GUNLOCKON00SCOPE_DFF, REQUEST_FILE);
    Bullet::Initialize(Kind::AntiTankMissile);
    SetAvailable(Kind::AntiTankMissile);
}

void AntiTankMissile::Finalize() {
    printf("%s::Finalize\n", s_name);
    Bullet::Finalize(Kind::AntiTankMissile);
}

AntiTankMissile::~AntiTankMissile() {
    delete m_model;
}

void AntiTankMissile::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    WeaponLockonBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
}

void AntiTankMissile::Update(float dt) {
    WeaponLockonBase::UpdateLockon(dt);
    m_model->Update(dt);
    SetSearchRay(m_model->GetFrameMatrix(1), Bullet::GetRange(m_kind));
    TickLockon(dt);
}

float AntiTankMissile::OnFire(const boost::shared_ptr<LockonTarget> &target, int shotIndex) {
    (void)shotIndex;
    Bullet::Create(m_kind, MakeBulletParam(this, m_model->GetFrameMatrix(2), target));
    PlayShotEffects();
    AddFiredCount(1);
    return 0.25f;
}

void AntiTankMissile::OnLockon() {
    AudioManager::Instance()->Play(SE_WV29_GUNLOCKON, 0, 0);
}

void AntiTankMissile::PlayShotEffects() {
    Matrix34 *matrix = m_model->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(SE_WV30_GUNLOFIRE, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(m_model->GetFrameMatrix(2), COMMON_EFFECT_GUN_MSL_A, m_owner);
    PlayEffect(m_model->GetFrameMatrix(0), COMMON_EFFECT_GUN_MSL_B, m_owner);
}

WeaponBase *AntiTankMissile::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new AntiTankMissile(owner);
}

Item *AntiTankMissile::CreateItem() {
    return new Item(&s_itemModel);
}

bool AntiTankMissile::IsAlwaysAimed() {
    return true;
}

} // namespace Weapon

/* The gadget type descriptor for "AntiTankMissile" (name inferred; USA 0x8051E4C8). */
GadgetTypeInfo g_antiTankMissileGadgetTypeInfo = {
    Weapon::AntiTankMissile::s_name,
    Weapon::AntiTankMissile::Initialize,
    Weapon::AntiTankMissile::Finalize,
    0,
    0,
    0x80,
    0xE6,
    4,
    0,
    0,
    0,
};

Weapon::Description g_antiTankMissileDescription = {
    Weapon::AntiTankMissile::s_name,
    Weapon::AntiTankMissile::Create,
    Weapon::AntiTankMissile::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    6,
    1,
    SE_WV02_GETWEAPON3,
    1.0f,
    1.0f,
    1.0f,
};
