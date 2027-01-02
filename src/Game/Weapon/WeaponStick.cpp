/* Weapon::Stick (class name from RTTI, with Weapon::WeaponStickBase as its only direct base) and
 * the 23 melee stick weapon variants (SurvivalKnife, EggSpear, Stick0100..Stick0700; USA (GUPE8P)
 * 0x800651D8..0x80067870, Japan (GUPJ8P) 0x800652C4..0x8006795C, PAL (GUPP8P)
 * 0x80065300..0x80067998). Definitions are in reverse address order (-inline deferred). */
#include "Game/Math/ColorARGB.h"
#include "Game/Effect/EffLocusMultiVtx.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Stage/StageGadgetFile.h"
#include "Game/System/Task.h"
#include "Game/Resource/ResourceKey.h"
#include "Game/Weapon/WeaponFile.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Weapon/WeaponItem.h"
#include "Game/Weapon/WeaponStickBase.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Sound/SoundId.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <cstdio>

namespace Weapon {

/* Weapon::Stick (class name from RTTI on vtable USA 0x8051F770): a melee stick weapon that strikes
 * along the line between model frames 0 and 1 and keeps a 2-point Test::EffLocusMultiVtx trail.
 * Member names and non-virtual method names are inferred from the code. */
class Stick : public WeaponStickBase {
  public:
    /* Only the Create functions call the constructors. The GameCube expands them there, and its
     * linker removes the copies. The PS2 release (SLUS-21261) calls them (0x30E600, 0x30E570). */
    Stick(const boost::weak_ptr<CharInfo> &owner, Kind::Id kind, const WeaponModelDesc *desc);
    Stick(const boost::weak_ptr<CharInfo> &owner, Kind::Id kind, int resourceKey,
          const WeaponModelDesc *desc);
    virtual ~Stick();
    /* Also places the model. */
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* Also advances the model and calls UpdateLine. */
    virtual void Update(float dt);
    /* Show or hide the model and the trail, when they exist. */
    virtual void Show();
    virtual void Hide();
    /* StartAttack also creates the trail, unless the stick is hidden or has one already; EndAttack
     * releases it. */
    virtual void StartAttack();
    virtual void EndAttack();

    /* Sets the stick's line to the positions of the model's frames 0 and 1, which are the trail's
     * points too. A trail that has finished is forgotten. */
    void UpdateLine();

    void ReleaseTrail() {
        if (m_trail) {
            m_trail->DetachPoints();
            m_trail = 0;
        }
    }

    /* 0x3C */ bool m_hidden;
    /* 0x40 */ Vector3 m_points[2]; /* the trail's points (its constructor gets them) */
    /* 0x58 */ Test::EffLocusMultiVtx *m_trail;
};
CHECK_SIZEOF_GC(Weapon::Stick, 0x5C);

Stick::Stick(const boost::weak_ptr<CharInfo> &owner, Kind::Id kind, const WeaponModelDesc *desc)
    : WeaponStickBase(owner, kind, 2.0f) {
    m_model = new WeaponModel(owner, desc);
    m_hidden = false;
    m_trail = 0;
}

Stick::Stick(const boost::weak_ptr<CharInfo> &owner, Kind::Id kind, int resourceKey,
             const WeaponModelDesc *desc)
    : WeaponStickBase(owner, kind, 2.0f) {
    m_model = new WeaponModel(owner, resourceKey, desc);
    m_hidden = false;
    m_trail = 0;
}

Stick::~Stick() {
    delete m_model;
    ReleaseTrail();
}

void Stick::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    WeaponStickBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
}

void Stick::Update(float dt) {
    WeaponStickBase::Update(dt);
    m_model->Update(dt);
    UpdateLine();
}

void Stick::Show() {
    if (m_model) {
        m_model->Show();
    }
    if (m_trail) {
        m_trail->Show();
    }
    m_hidden = false;
}

void Stick::Hide() {
    if (m_model) {
        m_model->Hide();
    }
    if (m_trail) {
        m_trail->Hide();
    }
    m_hidden = true;
}

void Stick::StartAttack() {
    if (!m_trail && !m_hidden) {
        ColorARGB color(0x80, 0x20, 0x0);
        m_trail = new Test::EffLocusMultiVtx(10, 2, m_points, 0, color);
        UpdateLine();
    }
    WeaponStickBase::StartAttack();
}

void Stick::EndAttack() {
    ReleaseTrail();
    WeaponStickBase::EndAttack();
}

void Stick::UpdateLine() {
    Vector3 start = GetTranslation(m_model->GetFrameMatrix(0));
    Vector3 end = GetTranslation(m_model->GetFrameMatrix(1));

    SetLine(start, end);

    if (m_trail) {
        if (!m_trail->IsAlive()) {
            m_trail = 0;
        } else {
            m_points[0] = start;
            m_points[1] = end;
        }
    }
}

} // namespace Weapon

#define DEFINE_STICK_WEAPON_MODEL(PartCount)                                                       \
    const int s_weaponNodeIds[2] = {0x233C, 0x233D};                                               \
    const WeaponModelDesc s_weaponModel = {s_weaponParts, PartCount, s_weaponNodeIds, 2}

#define DEFINE_STICK_ITEM_MODEL(PartCount)                                                         \
    const int s_itemNodeIds[2] = {0x2328, 0x801};                                                  \
    const WeaponModelDesc s_itemModel = {s_itemParts, PartCount, s_itemNodeIds, 2}

#define DEFINE_STICK_COMMON_FINALIZE()                                                             \
    void Finalize() {                                                                              \
        printf("%s::Finalize\n", s_name);                                                          \
    }

#define DEFINE_STICK_COMMON_TAIL(Variant, GadgetId, Ammo, HandPair)                                \
    GadgetTypeInfo g_##Variant##GadgetTypeInfo = {                                                 \
        Variant::s_name, Variant::Initialize, Variant::Finalize, 0, 0, 0x80, GadgetId, 4, 0, 0, 0, \
    };                                                                                             \
    Weapon::Description g_##Variant##Description = {                                               \
        Variant::s_name,                                                                           \
        Variant::Create,                                                                           \
        Variant::CreateItem,                                                                       \
        0,                                                                                         \
        MetersToUnits(0.1f),                                                                       \
        MetersToUnits(0.5f),                                                                       \
        Ammo,                                                                                      \
        HandPair,                                                                                  \
        SE_WV01_GETWEAPON2,                                                                        \
        0.0f,                                                                                      \
        0.0f,                                                                                      \
        0.0f,                                                                                      \
    }

#define DEFINE_STICK_1PART_MODELS(Res0)                                                            \
    const WeaponModelPartDesc s_weaponParts[1] = {                                                 \
        {-1, 0x2328, Res0, -1, 0, 0},                                                              \
    };                                                                                             \
    DEFINE_STICK_WEAPON_MODEL(1);                                                                  \
    const WeaponModelPartDesc s_itemParts[1] = {                                                   \
        {-1, 0x801, Res0, -1, 0, 0},                                                               \
    };                                                                                             \
    DEFINE_STICK_ITEM_MODEL(1)

#define DEFINE_STICK_2PART_MODELS(Res0, Res1)                                                      \
    const WeaponModelPartDesc s_weaponParts[2] = {                                                 \
        {-1, 0x2328, Res0, -1, 0, 0},                                                              \
        {0x233C, -1, Res1, -1, 0, 0},                                                              \
    };                                                                                             \
    DEFINE_STICK_WEAPON_MODEL(2);                                                                  \
    const WeaponModelPartDesc s_itemParts[2] = {                                                   \
        {-1, 0x801, Res0, -1, 0, 0},                                                               \
        {0x233C, -1, Res1, -1, 0, 0},                                                              \
    };                                                                                             \
    DEFINE_STICK_ITEM_MODEL(2)

#define DEFINE_STICK_DEFAULT_1PART(Variant, Res0, GadgetId, Ammo, HandPair)                        \
    namespace {                                                                                    \
    namespace Variant {                                                                            \
    const char *s_name = #Variant;                                                                 \
    DEFINE_STICK_1PART_MODELS(Res0);                                                               \
    void Initialize() {                                                                            \
        printf("%s::Initialize\n", s_name);                                                        \
        RequestResourceByIndex(Res0, REQUEST_FILE);                                                \
        Weapon::SetAvailable(Weapon::Kind::Variant);                                               \
    }                                                                                              \
    DEFINE_STICK_COMMON_FINALIZE()                                                                 \
    Weapon::WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner) {                           \
        return new Weapon::Stick(owner, Weapon::Kind::Variant, &s_weaponModel);                    \
    }                                                                                              \
    Weapon::Item *CreateItem() {                                                                   \
        return new Weapon::Item(&s_itemModel);                                                     \
    }                                                                                              \
    }                                                                                              \
    }                                                                                              \
    DEFINE_STICK_COMMON_TAIL(Variant, GadgetId, Ammo, HandPair)

#define DEFINE_STICK_STAGE_1PART(Variant, Res0, GadgetId)                                          \
    namespace {                                                                                    \
    namespace Variant {                                                                            \
    const char *s_name = #Variant;                                                                 \
    DEFINE_STICK_1PART_MODELS(Res0);                                                               \
    void Initialize() {                                                                            \
        printf("%s::Initialize\n", s_name);                                                        \
        RequestResourceByIndex(Res0, REQUEST_FILE);                                                \
        Weapon::SetAvailable(Weapon::Kind::Variant);                                               \
    }                                                                                              \
    DEFINE_STICK_COMMON_FINALIZE()                                                                 \
    Weapon::WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner) {                           \
        return new Weapon::Stick(owner, Weapon::Kind::Variant, RESOURCE_STAGE_GADGET,              \
                                 &s_weaponModel);                                                  \
    }                                                                                              \
    Weapon::Item *CreateItem() {                                                                   \
        return new Weapon::Item(RESOURCE_STAGE_GADGET, &s_itemModel);                              \
    }                                                                                              \
    }                                                                                              \
    }                                                                                              \
    DEFINE_STICK_COMMON_TAIL(Variant, GadgetId, 4, 3)

#define DEFINE_STICK_STAGE_2PART(Variant, Res0, Res1, GadgetId)                                    \
    namespace {                                                                                    \
    namespace Variant {                                                                            \
    const char *s_name = #Variant;                                                                 \
    DEFINE_STICK_2PART_MODELS(Res0, Res1);                                                         \
    void Initialize() {                                                                            \
        printf("%s::Initialize\n", s_name);                                                        \
        RequestResourceByIndex(Res0, REQUEST_FILE);                                                \
        RequestResourceByIndex(Res1, REQUEST_FILE);                                                \
        Weapon::SetAvailable(Weapon::Kind::Variant);                                               \
    }                                                                                              \
    DEFINE_STICK_COMMON_FINALIZE()                                                                 \
    Weapon::WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner) {                           \
        return new Weapon::Stick(owner, Weapon::Kind::Variant, RESOURCE_STAGE_GADGET,              \
                                 &s_weaponModel);                                                  \
    }                                                                                              \
    Weapon::Item *CreateItem() {                                                                   \
        return new Weapon::Item(RESOURCE_STAGE_GADGET, &s_itemModel);                              \
    }                                                                                              \
    }                                                                                              \
    }                                                                                              \
    DEFINE_STICK_COMMON_TAIL(Variant, GadgetId, 4, 3)

DEFINE_STICK_DEFAULT_1PART(SurvivalKnife, WeaponFile::GUNSWORD00_DFF, 0xFA, 6, 2);
DEFINE_STICK_DEFAULT_1PART(EggSpear, WeaponFile::EGGSWORD00_DFF, 0xFD, 6, 3);
DEFINE_STICK_STAGE_1PART(Stick0100, StageGadgetFile::STG0100_CT0100STICK_DFF, 0xFE);
DEFINE_STICK_STAGE_2PART(Stick0200, StageGadgetFile::STG0200_DE0000STICK_DFF,
                         StageGadgetFile::STG0200_DE0000STICK_BASE_G_DFF, 0xFF);
DEFINE_STICK_STAGE_1PART(Stick0201, StageGadgetFile::STG0201_CN0000STICK_DFF, 0x100);
DEFINE_STICK_STAGE_1PART(Stick0202, StageGadgetFile::STG0202_CT0202STICK_DFF, 0x101);
DEFINE_STICK_STAGE_2PART(Stick0301, StageGadgetFile::STG0301_JG0301STICK_DFF,
                         StageGadgetFile::STG0301_JG0301STICKLEAF_DFF, 0x103);
DEFINE_STICK_STAGE_1PART(Stick0302, StageGadgetFile::STG0302_PR0302STICK_DFF, 0x104);
DEFINE_STICK_STAGE_1PART(Stick0400, StageGadgetFile::STG0400_CT0400STICK_DFF, 0x105);
DEFINE_STICK_STAGE_2PART(Stick0401, StageGadgetFile::STG0401_A20000STICK_DFF,
                         StageGadgetFile::STG0401_A20000STICKGLARE_DFF, 0x106);
DEFINE_STICK_STAGE_1PART(Stick0402, StageGadgetFile::STG0402_CN0000STICK_DFF, 0x107);
DEFINE_STICK_STAGE_2PART(Stick0403, StageGadgetFile::STG0403_DE0000STICK_DFF,
                         StageGadgetFile::STG0403_DE0000STICK_BASE_G_DFF, 0x108);
DEFINE_STICK_STAGE_2PART(Stick0404, StageGadgetFile::STG0404_JG0404STICK_DFF,
                         StageGadgetFile::STG0404_JG0404STICKLEAF_DFF, 0x109);
DEFINE_STICK_STAGE_1PART(Stick0501, StageGadgetFile::STG0501_BS0000STICK_DFF, 0x10B);
DEFINE_STICK_STAGE_1PART(Stick0502, StageGadgetFile::STG0502_JG0502STICK_DFF, 0x10C);
DEFINE_STICK_STAGE_2PART(Stick0503, StageGadgetFile::STG0503_A10503STICK_DFF,
                         StageGadgetFile::STG0503_A10503STICKGLARE_DFF, 0x10D);
DEFINE_STICK_STAGE_2PART(Stick0504, StageGadgetFile::STG0504_A20000STICK_DFF,
                         StageGadgetFile::STG0504_A20000STICKGLARE_DFF, 0x10E);
DEFINE_STICK_STAGE_1PART(Stick0600, StageGadgetFile::STG0600_BS0000STICK_DFF, 0x10F);
DEFINE_STICK_STAGE_1PART(Stick0601, StageGadgetFile::STG0601_DM0000STICK_DFF, 0x110);
DEFINE_STICK_STAGE_1PART(Stick0602, StageGadgetFile::STG0602_BS0602STICK_DFF, 0x111);
DEFINE_STICK_STAGE_2PART(Stick0603, StageGadgetFile::STG0603_A10603STICK_DFF,
                         StageGadgetFile::STG0603_A10603STICKGLARE_DFF, 0x112);
DEFINE_STICK_STAGE_1PART(Stick0604, StageGadgetFile::STG0604_DM0000STICK_DFF, 0x113);
DEFINE_STICK_STAGE_1PART(Stick0700, StageGadgetFile::STG0700_DM0000STICK_DFF, 0x114);
