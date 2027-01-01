/* Weapon::BlackSword (class name from RTTI, with Weapon::WeaponStickBase as its only direct base):
 * a weapon stick (Kind::BlackSword) that strikes along the line between the positions of its
 * model's frames 0 and 1 and keeps a 7-point Test::EffLocusMultiVtx trail on the blade. File name
 * inferred from the class. Member names and the names of the static and non-virtual methods are
 * inferred from the code. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include <cstdio>
#include "Game/Math/ColorARGB.h"
#include "Game/Effect/EffLocusMultiVtx.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/System/Task.h"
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

namespace Weapon {

class BlackSword : public WeaponStickBase {
  public:
    BlackSword(const boost::weak_ptr<CharInfo> &owner);
    virtual ~BlackSword();
    /* Also places the model and keeps the position and the rotation for the trail. */
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* Also advances the model and calls UpdateLine. */
    virtual void Update(float dt);
    /* Show or hide the model and the trail, when they exist. */
    virtual void Show();
    virtual void Hide();
    /* StartAttack also creates the trail, unless the sword is hidden or has one already; EndAttack
     * releases it. The trail needs a call of SetTransform first: the constructor leaves
     * m_trailPosition unset. */
    virtual void StartAttack();
    virtual void EndAttack();

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    /* Sets the stick's line to the positions of the model's frames 0 and 1 and places the trail's
     * points along the blade. A trail that has finished is forgotten. */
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

    /* 0x3C */ bool m_hidden;
    /* Where SetTransform placed the sword last. */
    /* 0x40 */ Vector3 m_trailPosition;
    /* 0x4C */ Angle3 m_trailRotation;
    /* 0x58 */ Vector3 m_points[7]; /* the trail's 7 points */
    /* 0xAC */ Test::EffLocusMultiVtx *m_trail;
};
CHECK_SIZEOF_GC(Weapon::BlackSword, 0xB0);
CHECK_SIZEOF_PS2(Weapon::BlackSword, 0x100);

const char *BlackSword::s_name = "BlackSword";

static const WeaponModelPartDesc s_weaponParts[2] = {
    {-1, 0x2328, WeaponFile::BKSWORD00_DFF, -1, 0, 0},
    {0x233C, -1, WeaponFile::BKSWORD00EFF_DFF, -1, 0, 0},
};

static const int s_weaponNodeIds[2] = {0x233C, 0x233D};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 2, s_weaponNodeIds, 2};

static const WeaponModelPartDesc s_itemParts[2] = {
    {-1, 0x801, WeaponFile::BKSWORD00_DFF, -1, 0, 0},
    {0x233C, -1, WeaponFile::BKSWORD00EFF_DFF, -1, 0, 0},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 2, s_itemNodeIds, 2};

void BlackSword::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::BKSWORD00_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKSWORD00EFF_UVA, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKSWORD00EFF_DFF, REQUEST_FILE);
    SetAvailable(Kind::BlackSword);
}

void BlackSword::Finalize() {
    printf("%s::Finalize\n", s_name);
}

BlackSword::BlackSword(const boost::weak_ptr<CharInfo> &owner)
    : WeaponStickBase(owner, Kind::BlackSword, 4.0f) {
    m_model = new WeaponModel(owner, &s_weaponModel);
    m_hidden = false;
    m_trail = 0;
}

BlackSword::~BlackSword() {
    delete m_model;
    ReleaseTrail();
}

void BlackSword::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    WeaponStickBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
    m_trailPosition = *position;
    m_trailRotation = *rotation;
}

void BlackSword::Update(float dt) {
    WeaponStickBase::Update(dt);
    m_model->Update(dt);
    UpdateLine();
}

void BlackSword::Show() {
    if (m_model) {
        m_model->Show();
    }
    if (m_trail) {
        m_trail->Show();
    }
    m_hidden = false;
}

void BlackSword::Hide() {
    if (m_model) {
        m_model->Hide();
    }
    if (m_trail) {
        m_trail->Hide();
    }
    m_hidden = true;
}

void BlackSword::StartAttack() {
    if (!m_trail && !m_hidden) {
        ColorARGB color(0x80, 0x0, 0x60);
        m_trail = new Test::EffLocusMultiVtx(10, 7, m_points, 0, color);
        UpdateLine();
    }
    WeaponStickBase::StartAttack();
}

void BlackSword::EndAttack() {
    ReleaseTrail();
    WeaponStickBase::EndAttack();
}

void BlackSword::UpdateLine() {
    Vector3 start = GetTranslation(m_model->GetFrameMatrix(0));
    Vector3 end = GetTranslation(m_model->GetFrameMatrix(1));

    SetLine(start, end);

    if (m_trail) {
        if (!m_trail->IsAlive()) {
            m_trail = 0;
        } else {
            Matrix34 matrix(Matrix34::Translation(m_trailPosition));
            float scale = GetScale();

            matrix.RotateY(m_trailRotation.y);
            matrix.RotateX(m_trailRotation.x);
            matrix.RotateZ(m_trailRotation.z);

            m_points[0] = matrix * Vector3(0.24f, -5.05f * scale, -0.31f);
            m_points[1] = matrix * Vector3(0.45f, -9.08f * scale, -1.25f);
            m_points[2] = matrix * Vector3(0.5f, -9.44f * scale, -3.13f);
            m_points[3] = matrix * Vector3(0.4f, -10.7f * scale, -0.9f);
            m_points[4] = matrix * Vector3(-0.2f, -16.5f * scale, 2.6f);
            m_points[5] = matrix * Vector3(0.4f, -22.4f * scale, 2.31f);
            m_points[6] = matrix * Vector3(0.51f, -26.2f * scale, 1.17f);
        }
    }
}

WeaponBase *BlackSword::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new BlackSword(owner);
}

Item *BlackSword::CreateItem() {
    return new Item(&s_itemModel);
}

} // namespace Weapon

/* The gadget type descriptor for "BlackSword" (name inferred; USA 0x8051E870). */
GadgetTypeInfo g_blackSwordGadgetTypeInfo = {
    Weapon::BlackSword::s_name,
    Weapon::BlackSword::Initialize,
    Weapon::BlackSword::Finalize,
    0,
    0,
    0x80,
    0xFB,
    4,
    0,
    0,
    0,
};

Weapon::Description g_blackSwordDescription = {
    Weapon::BlackSword::s_name,
    Weapon::BlackSword::Create,
    Weapon::BlackSword::CreateItem,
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
