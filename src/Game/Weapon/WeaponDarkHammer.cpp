/* Weapon::DarkHammer (class name from RTTI, with Weapon::WeaponStickBase as its only direct base):
 * a weapon stick that strikes along the line between the positions of its model's frames 0 and 1
 * and keeps a Test::EffLocusMultiVtx task (the trail; name inferred) on that line while it attacks.
 * File name inferred from the class. Member names and the names of the static and non-virtual
 * methods are inferred from the code. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include <cstdio>
#include "Game/Math/ColorARGB.h"
#include "Game/Effect/EffLocusMultiVtx.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/System/Task.h"
#include "Game/Weapon/WeaponFile.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Sound/SoundId.h"
#include "Game/Weapon/WeaponItem.h"
#include "Game/Weapon/WeaponStickBase.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

class DarkHammer : public WeaponStickBase {
  public:
    DarkHammer(const boost::weak_ptr<CharInfo> &owner);
    virtual ~DarkHammer();
    /* Also places the model and keeps the position and the rotation. */
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* Also advances the model and calls UpdateLine. */
    virtual void Update(float dt);
    /* Show or hide the model and the trail, when they exist. */
    virtual void Show();
    virtual void Hide();
    /* StartAttack also creates the trail, unless the hammer is hidden or has one already; EndAttack
     * releases it. */
    virtual void StartAttack();
    virtual void EndAttack();

    /* The functions of the weapon kind's description and descriptor. Initialize and Finalize
     * print "<s_name>::Initialize" and "<s_name>::Finalize". */
    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    /* Sets the stick's line to the positions of the model's frames 0 and 1, which are the trail's
     * points too. A trail that has finished is forgotten. */
    void UpdateLine();

    /* Calls the trail's DetachPoints, which stops it reading m_points, and forgets it, if there is
     * one. */
    void ReleaseTrail() {
        if (m_trail) {
            m_trail->DetachPoints();
            m_trail = 0;
        }
    }

    static const char *s_name;

    /* As in BlackSword, where SetTransform placed the hammer last. Nothing reads them: the points
     * of this trail are the ends of the stick's line. */
    /* 0x3C */ Vector3 m_trailPosition;
    /* 0x48 */ Angle3 m_trailRotation;
    /* 0x54 */ bool m_hidden;
    /* 0x58 */ Vector3 m_points[2]; /* the trail's points (its constructor gets them) */
    /* 0x70 */ Test::EffLocusMultiVtx *m_trail;
};
CHECK_SIZEOF_GC(Weapon::DarkHammer, 0x74);
CHECK_SIZEOF_PS2(Weapon::DarkHammer, 0xA0);

const char *DarkHammer::s_name = "DarkHammer";

/* The model descriptions of the weapon and of its item. */
static const WeaponModelMotionDesc s_motions[1] = {{WeaponFile::BKSWORD01CORE_ANM_MTN, 0, 0}};

static const WeaponModelPartDesc s_weaponParts[2] = {
    {-1, 0x2328, WeaponFile::BKSWORD01_DFF, -1, 0, 0},
    {0x233C, -1, WeaponFile::BKSWORD01CORE_DFF, WeaponFile::BKSWORD01CORE_BON, s_motions, 1},
};

static const int s_weaponNodeIds[2] = {0x233C, 0x233D};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 2, s_weaponNodeIds, 2};

static const WeaponModelPartDesc s_itemParts[2] = {
    {-1, 0x801, WeaponFile::BKSWORD01_DFF, -1, 0, 0},
    {0x233C, -1, WeaponFile::BKSWORD01CORE_DFF, WeaponFile::BKSWORD01CORE_BON, s_motions, 1},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 2, s_itemNodeIds, 2};

DarkHammer::DarkHammer(const boost::weak_ptr<CharInfo> &owner)
    : WeaponStickBase(owner, Kind::DarkHammer, 6.0f) {
    m_hidden = false;
    m_model = new WeaponModel(owner, &s_weaponModel);
    m_trail = 0;
}

DarkHammer::~DarkHammer() {
    delete m_model;
    ReleaseTrail();
}

void DarkHammer::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    WeaponStickBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
    m_trailPosition = *position;
    m_trailRotation = *rotation;
}

void DarkHammer::Update(float dt) {
    WeaponStickBase::Update(dt);
    m_model->Update(dt);
    UpdateLine();
}

void DarkHammer::Show() {
    if (m_model) {
        m_model->Show();
    }
    if (m_trail) {
        m_trail->Show();
    }
    m_hidden = false;
}

void DarkHammer::Hide() {
    if (m_model) {
        m_model->Hide();
    }
    if (m_trail) {
        m_trail->Hide();
    }
    m_hidden = true;
}

void DarkHammer::StartAttack() {
    if (!m_trail && !m_hidden) {
        ColorARGB color(0x80, 0x20, 0);
        m_trail = new Test::EffLocusMultiVtx(10, 2, m_points, 0, color);
        UpdateLine();
    }
    WeaponStickBase::StartAttack();
}

void DarkHammer::EndAttack() {
    ReleaseTrail();
    WeaponStickBase::EndAttack();
}

void DarkHammer::UpdateLine() {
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

void DarkHammer::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::BKSWORD01_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKSWORD01CORE_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKSWORD01CORE_BON, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKSWORD01CORE_ANM_MTN, REQUEST_FILE);
    SetAvailable(Kind::DarkHammer);
}

void DarkHammer::Finalize() {
    printf("%s::Finalize\n", s_name);
}

WeaponBase *DarkHammer::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new DarkHammer(owner);
}

Item *DarkHammer::CreateItem() {
    return new Item(&s_itemModel);
}

} // namespace Weapon

GadgetTypeInfo g_darkHammerGadgetTypeInfo = {
    Weapon::DarkHammer::s_name,
    Weapon::DarkHammer::Initialize,
    Weapon::DarkHammer::Finalize,
    0,
    0,
    0x80,
    0xFC,
    4,
    0,
    0,
    0,
};

Weapon::Description g_darkHammerDescription = {
    Weapon::DarkHammer::s_name,
    Weapon::DarkHammer::Create,
    Weapon::DarkHammer::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    6,
    3,
    SE_WV01_GETWEAPON2,
    0.0f,
    0.0f,
    0.0f,
};
