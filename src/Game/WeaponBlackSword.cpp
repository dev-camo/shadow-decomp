/* Weapon::BlackSword (class name from RTTI, with Weapon::WeaponStickBase as its only direct base):
 * a weapon stick of type 0x1F that strikes along the line between the positions of its model's
 * frames 0 and 1 and keeps a 7-point Test::EffLocusMultiVtx trail on the blade. File name inferred
 * from the class. Member names and the names of the static and non-virtual methods are inferred
 * from the code. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include <cstdio>
#include "Game/DebugDisp.h"
#include "Game/EffLocusMultiVtx.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/Task.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWeaponModel_800631FC.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponStickBase.h"
#include "Game/fn_8006_resource_list.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

/* The weapon type of the BlackSword (passed to WeaponStickBase as its type). */
static const int kBlackSwordType = 0x1F;

class BlackSword : public WeaponStickBase {
  public:
    BlackSword(const boost::weak_ptr<CharInfo> &owner);
    virtual ~BlackSword();
    /* Copies position and rotation into field_0x40 and field_0x4C and forwards them to
     * fn_800632E8(field_0x1C, ...). Requires a live field_0x1C model and non-null position and
     * rotation pointers. */
    virtual void fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation);
    /* Advances the base stick and field_0x1C model by dt, then calls UpdateLine. Requires a live
     * field_0x1C model with usable frame-0 storage (see UpdateLine). */
    virtual void Update(float dt);
    /* Forwards field_0x1C (if non-null) to fn_80063130/fn_80063154, notifies m_trail (if non-null)
     * via fn_802DE9BC/fn_802DE9CC, and clears or sets field_0x3C. */
    virtual void fn_8005CF64();
    virtual void fn_8005CF38();
    /* Creates a 7-point trail borrowing m_points[0..6] when m_trail is null and field_0x3C is
     * clear, immediately calls UpdateLine, and starts the base attack. Requires fn_8005CFF0 to
     * have initialized field_0x40 before the first active trail update (the constructor leaves
     * field_0x40 uninitialized while zeroing field_0x4C); the trail borrows m_points[0..6] until
     * ReleaseTrail detaches them (via EndAttack or ~BlackSword) or the trail task can no longer
     * update. */
    virtual void StartAttack();
    /* Releases m_trail (if non-null) and ends the base attack. */
    virtual void EndAttack();

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    /* Sets the stick's line from model frames 0 and 1 (fn_80063234 falls back to frame 0 when
     * frame 1 is out of range; requires a live field_0x1C model with usable frame-0 storage). When
     * m_trail is non-null, updates m_points[0..6] from field_0x40, field_0x4C, and GetScale()
     * while fn_8004EAC0(m_trail) is true (requiring fn_8005CFF0 to have populated field_0x40
     * beforehand), and otherwise clears m_trail without releasing it. The trail borrows
     * m_points[0..6] until ReleaseTrail detaches them or the trail task can no longer update. */
    void UpdateLine();

    /* Calls the trail's fn_802DE9DC, which stops it reading m_points, and forgets it, if there is
     * one. */
    void ReleaseTrail() {
        if (m_trail != 0) {
            m_trail->fn_802DE9DC();
            m_trail = 0;
        }
    }

    static const char *s_name;

    /* 0x3C */ bool field_0x3C; /* set by fn_8005CF38, cleared by fn_8005CF64 */
    /* 0x40 */ Fn8040Vector3 field_0x40;
    /* 0x4C */ UnkRotation3 field_0x4C;
    /* 0x58 */ Fn8040Vector3 m_points[7]; /* the trail's 7 points */
    /* 0xAC */ Test::EffLocusMultiVtx *m_trail;
};
CHECK_SIZEOF(Weapon::BlackSword, 0xB0);

const char *BlackSword::s_name = "BlackSword";

static const UnkWeaponModelPart_8006465C s_weaponParts[2] = {
    {-1, 0x2328, 0x1A, -1, 0, 0},
    {0x233C, -1, 0x1B, -1, 0, 0},
};

static const int s_weaponNumbers[2] = {0x233C, 0x233D};

static const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 2, s_weaponNumbers, 2};

static const UnkWeaponModelPart_8006465C s_itemParts[2] = {
    {-1, 0x801, 0x1A, -1, 0, 0},
    {0x233C, -1, 0x1B, -1, 0, 0},
};

static const int s_itemNumbers[2] = {0x2328, 0x801};

static const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 2, s_itemNumbers, 2};

void BlackSword::Initialize() {
    printf("%s::Initialize\n", s_name);
    fn_8006B50C(0x1A, 0);
    fn_8006B50C(0x2, 0);
    fn_8006B50C(0x1B, 0);
    fn_8005B760(kBlackSwordType);
}

void BlackSword::Finalize() {
    printf("%s::Finalize\n", s_name);
}

BlackSword::BlackSword(const boost::weak_ptr<CharInfo> &owner)
    : WeaponStickBase(owner, kBlackSwordType, 4.0f), field_0x4C(0.0f, 0.0f, 0.0f) {
    field_0x1C = new UnkWeaponModel_800631FC(owner, &s_weaponModel);
    field_0x3C = false;
    m_trail = 0;
}

BlackSword::~BlackSword() {
    delete field_0x1C;
    ReleaseTrail();
}

void BlackSword::fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    WeaponStickBase::fn_8005CFF0(position, rotation);
    fn_800632E8(field_0x1C, position, rotation);
    field_0x40 = *position;
    field_0x4C = *rotation;
}

void BlackSword::Update(float dt) {
    WeaponStickBase::Update(dt);
    fn_800632A0(field_0x1C, dt);
    UpdateLine();
}

void BlackSword::fn_8005CF64() {
    if (field_0x1C != 0) {
        fn_80063130(field_0x1C);
    }
    if (m_trail != 0) {
        m_trail->fn_802DE9BC();
    }
    field_0x3C = false;
}

void BlackSword::fn_8005CF38() {
    if (field_0x1C != 0) {
        fn_80063154(field_0x1C);
    }
    if (m_trail != 0) {
        m_trail->fn_802DE9CC();
    }
    field_0x3C = true;
}

void BlackSword::StartAttack() {
    if (m_trail == 0 && !field_0x3C) {
        UnkDebugColor_802E0E84 color(0x80, 0x0, 0x60);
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
    Fn8040Vector3 start = fn_8040FB08(fn_80063234(field_0x1C, 0));
    Fn8040Vector3 end = fn_8040FB08(fn_80063234(field_0x1C, 1));

    SetLine(start, end);

    if (m_trail != 0) {
        if (!fn_8004EAC0(m_trail)) {
            m_trail = 0;
        } else {
            Fn8040Matrix34 matrix(fn_8040B034(field_0x40));
            float scale = GetScale();

            fn_8040B848(&matrix, field_0x4C.y);
            fn_8040B884(&matrix, field_0x4C.x);
            fn_8040B80C(&matrix, field_0x4C.z);

            m_points[0] = matrix * Fn8040Vector3(0.24f, -5.05f * scale, -0.31f);
            m_points[1] = matrix * Fn8040Vector3(0.45f, -9.08f * scale, -1.25f);
            m_points[2] = matrix * Fn8040Vector3(0.5f, -9.44f * scale, -3.13f);
            m_points[3] = matrix * Fn8040Vector3(0.4f, -10.7f * scale, -0.9f);
            m_points[4] = matrix * Fn8040Vector3(-0.2f, -16.5f * scale, 2.6f);
            m_points[5] = matrix * Fn8040Vector3(0.4f, -22.4f * scale, 2.31f);
            m_points[6] = matrix * Fn8040Vector3(0.51f, -26.2f * scale, 1.17f);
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

/* The weapon description record for "BlackSword" (name inferred; USA 0x8051E894).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * storing 1.0f and 5.0f in __sinit. Revisit when the original initializer is found. */
UnkWeaponDescription_8005B9D4 g_blackSwordDescription = {
    Weapon::BlackSword::s_name,
    Weapon::BlackSword::Create,
    Weapon::BlackSword::CreateItem,
    0,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    6,
    3,
    0x2001,
    0.0f,
    0.0f,
    0.0f,
};
