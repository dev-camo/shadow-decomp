/* Weapon::Stick (class name from RTTI, with Weapon::WeaponStickBase as its only direct base) and
 * the 23 melee stick weapon variants (SurvivalKnife, EggSpear, Stick0100..Stick0700; USA (GUPE8P)
 * 0x800651D8..0x80067870, Japan (GUPJ8P) 0x800652C4..0x8006795C, PAL (GUPP8P)
 * 0x80065300..0x80067998). Definitions are in reverse address order (-inline deferred). */
/* Matching workaround: TNumEdit.h is included only for the RTTI data that its never-called
 * stand-in functions emit at the start of this file's .data, .sdata, and .rodata (USA 0x8051EFA0,
 * 0x805E3D48, 0x804ADB68; see TNumEdit.h). This file does not use TNumEdit. Revisit when the
 * header that originally emitted those records is identified. */
#include "Game/TNumEdit.h"
#include "Game/DebugDisp.h"
#include "Game/EffLocusMultiVtx.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/Task.h"
#include "Game/UnkResourceKey.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWeaponModel_800631FC.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponStickBase.h"
#include "Game/fn_8006_resource_list.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <cstdio>

namespace Weapon {

/* Weapon::Stick (class name from RTTI on vtable USA 0x8051F770): a melee stick weapon that strikes
 * along the line between model frames 0 and 1 and keeps a 2-point Test::EffLocusMultiVtx trail.
 * Member names and non-virtual method names are inferred from the code. */
class Stick : public WeaponStickBase {
  public:
    Stick(const boost::weak_ptr<CharInfo> &owner, int type, const UnkWeaponModelDesc_8006465C *desc)
        : WeaponStickBase(owner, type, 2.0f) {
        field_0x1C = new UnkWeaponModel_800631FC(owner, desc);
        field_0x3C = false;
        m_trail = 0;
    }

    Stick(const boost::weak_ptr<CharInfo> &owner, int type, int resourceKey,
          const UnkWeaponModelDesc_8006465C *desc)
        : WeaponStickBase(owner, type, 2.0f) {
        field_0x1C = new UnkWeaponModel_800631FC(owner, resourceKey, desc);
        field_0x3C = false;
        m_trail = 0;
    }

    virtual ~Stick();
    /* Forwards position and rotation to WeaponBase and the model (requires live field_0x1C). */
    virtual void fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation);
    /* Advances the base stick and field_0x1C model by dt, then calls UpdateLine (requires live
     * field_0x1C with usable frame-0 storage). */
    virtual void Update(float dt);
    /* Shows or hides field_0x1C and m_trail (if non-null) and clears or sets field_0x3C. */
    virtual void fn_8005CF64();
    virtual void fn_8005CF38();
    /* Creates a 2-point trail borrowing m_points[0..1] when m_trail is null and field_0x3C is
     * clear, immediately calls UpdateLine, and starts the base attack. */
    virtual void StartAttack();
    /* Releases m_trail (if non-null) and ends the base attack. */
    virtual void EndAttack();

    /* Sets the stick's line from model frames 0 and 1 (requires live field_0x1C with usable
     * frame-0 storage) and updates m_points[0..1] while m_trail is active. When
     * fn_8004EAC0(m_trail) is false, forgets m_trail without calling fn_802DE9DC (the trail keeps
     * borrowing m_points in that case). */
    void UpdateLine();

    void ReleaseTrail() {
        if (m_trail != 0) {
            m_trail->fn_802DE9DC();
            m_trail = 0;
        }
    }

    /* 0x3C */ bool field_0x3C;
    /* 0x40 */ Fn8040Vector3 m_points[2];
    /* 0x58 */ Test::EffLocusMultiVtx *m_trail;
};
CHECK_SIZEOF(Weapon::Stick, 0x5C);

Stick::~Stick() {
    delete field_0x1C;
    ReleaseTrail();
}

void Stick::fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    WeaponStickBase::fn_8005CFF0(position, rotation);
    fn_800632E8(field_0x1C, position, rotation);
}

void Stick::Update(float dt) {
    WeaponStickBase::Update(dt);
    fn_800632A0(field_0x1C, dt);
    UpdateLine();
}

void Stick::fn_8005CF64() {
    if (field_0x1C != 0) {
        fn_80063130(field_0x1C);
    }
    if (m_trail != 0) {
        m_trail->fn_802DE9BC();
    }
    field_0x3C = false;
}

void Stick::fn_8005CF38() {
    if (field_0x1C != 0) {
        fn_80063154(field_0x1C);
    }
    if (m_trail != 0) {
        m_trail->fn_802DE9CC();
    }
    field_0x3C = true;
}

void Stick::StartAttack() {
    if (m_trail == 0 && !field_0x3C) {
        UnkDebugColor_802E0E84 color(0x80, 0x20, 0x0);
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
    Fn8040Vector3 start = fn_8040FB08(fn_80063234(field_0x1C, 0));
    Fn8040Vector3 end = fn_8040FB08(fn_80063234(field_0x1C, 1));

    SetLine(start, end);

    if (m_trail != 0) {
        if (!fn_8004EAC0(m_trail)) {
            m_trail = 0;
        } else {
            m_points[0] = start;
            m_points[1] = end;
        }
    }
}

} // namespace Weapon

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * storing 1.0f and 5.0f in __sinit (same as WeaponBlackSword.cpp). Revisit when the original
 * initializer is found. */
#define DEFINE_STICK_WEAPON_MODEL(PartCount)                                                       \
    const int s_weaponNumbers[2] = {0x233C, 0x233D};                                               \
    const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, PartCount, s_weaponNumbers, 2}

#define DEFINE_STICK_ITEM_MODEL(PartCount)                                                         \
    const int s_itemNumbers[2] = {0x2328, 0x801};                                                  \
    const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, PartCount, s_itemNumbers, 2}

#define DEFINE_STICK_COMMON_FINALIZE()                                                             \
    void Finalize() {                                                                              \
        printf("%s::Finalize\n", s_name);                                                          \
    }

#define DEFINE_STICK_COMMON_TAIL(Variant, GadgetId, Desc18, Desc1C)                                \
    GadgetTypeInfo g_##Variant##GadgetTypeInfo = {                                                 \
        Variant::s_name, Variant::Initialize, Variant::Finalize, 0, 0, 0x80, GadgetId, 4, 0, 0, 0, \
    };                                                                                             \
    UnkWeaponDescription_8005B9D4 g_##Variant##Description = {                                     \
        Variant::s_name,                                                                           \
        Variant::Create,                                                                           \
        Variant::CreateItem,                                                                       \
        0,                                                                                         \
        UnkStartupFloat_800E2570(1.0f).value,                                                      \
        UnkStartupFloat_800E2570(5.0f).value,                                                      \
        Desc18,                                                                                    \
        Desc1C,                                                                                    \
        0x2001,                                                                                    \
        0.0f,                                                                                      \
        0.0f,                                                                                      \
        0.0f,                                                                                      \
    }

#define DEFINE_STICK_1PART_MODELS(Res0)                                                            \
    const UnkWeaponModelPart_8006465C s_weaponParts[1] = {                                         \
        {-1, 0x2328, Res0, -1, 0, 0},                                                              \
    };                                                                                             \
    DEFINE_STICK_WEAPON_MODEL(1);                                                                  \
    const UnkWeaponModelPart_8006465C s_itemParts[1] = {                                           \
        {-1, 0x801, Res0, -1, 0, 0},                                                               \
    };                                                                                             \
    DEFINE_STICK_ITEM_MODEL(1)

#define DEFINE_STICK_2PART_MODELS(Res0, Res1)                                                      \
    const UnkWeaponModelPart_8006465C s_weaponParts[2] = {                                         \
        {-1, 0x2328, Res0, -1, 0, 0},                                                              \
        {0x233C, -1, Res1, -1, 0, 0},                                                              \
    };                                                                                             \
    DEFINE_STICK_WEAPON_MODEL(2);                                                                  \
    const UnkWeaponModelPart_8006465C s_itemParts[2] = {                                           \
        {-1, 0x801, Res0, -1, 0, 0},                                                               \
        {0x233C, -1, Res1, -1, 0, 0},                                                              \
    };                                                                                             \
    DEFINE_STICK_ITEM_MODEL(2)

#define DEFINE_STICK_DEFAULT_1PART(Variant, WeaponType, Res0, GadgetId, Desc18, Desc1C)            \
    namespace {                                                                                    \
    namespace Variant {                                                                            \
    const char *s_name = #Variant;                                                                 \
    DEFINE_STICK_1PART_MODELS(Res0);                                                               \
    void Initialize() {                                                                            \
        printf("%s::Initialize\n", s_name);                                                        \
        fn_8006B50C(Res0, 0);                                                                      \
        fn_8005B760(WeaponType);                                                                   \
    }                                                                                              \
    DEFINE_STICK_COMMON_FINALIZE()                                                                 \
    Weapon::WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner) {                           \
        return new Weapon::Stick(owner, WeaponType, &s_weaponModel);                               \
    }                                                                                              \
    Weapon::Item *CreateItem() {                                                                   \
        return new Weapon::Item(&s_itemModel);                                                     \
    }                                                                                              \
    }                                                                                              \
    }                                                                                              \
    DEFINE_STICK_COMMON_TAIL(Variant, GadgetId, Desc18, Desc1C)

#define DEFINE_STICK_STAGE_1PART(Variant, WeaponType, Res0, GadgetId)                              \
    namespace {                                                                                    \
    namespace Variant {                                                                            \
    const char *s_name = #Variant;                                                                 \
    DEFINE_STICK_1PART_MODELS(Res0);                                                               \
    void Initialize() {                                                                            \
        printf("%s::Initialize\n", s_name);                                                        \
        fn_8006B50C(Res0, 0);                                                                      \
        fn_8005B760(WeaponType);                                                                   \
    }                                                                                              \
    DEFINE_STICK_COMMON_FINALIZE()                                                                 \
    Weapon::WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner) {                           \
        return new Weapon::Stick(owner, WeaponType, RESOURCE_STAGE_GADGET, &s_weaponModel);        \
    }                                                                                              \
    Weapon::Item *CreateItem() {                                                                   \
        return new Weapon::Item(RESOURCE_STAGE_GADGET, &s_itemModel);                              \
    }                                                                                              \
    }                                                                                              \
    }                                                                                              \
    DEFINE_STICK_COMMON_TAIL(Variant, GadgetId, 4, 3)

#define DEFINE_STICK_STAGE_2PART(Variant, WeaponType, Res0, Res1, GadgetId)                        \
    namespace {                                                                                    \
    namespace Variant {                                                                            \
    const char *s_name = #Variant;                                                                 \
    DEFINE_STICK_2PART_MODELS(Res0, Res1);                                                         \
    void Initialize() {                                                                            \
        printf("%s::Initialize\n", s_name);                                                        \
        fn_8006B50C(Res0, 0);                                                                      \
        fn_8006B50C(Res1, 0);                                                                      \
        fn_8005B760(WeaponType);                                                                   \
    }                                                                                              \
    DEFINE_STICK_COMMON_FINALIZE()                                                                 \
    Weapon::WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner) {                           \
        return new Weapon::Stick(owner, WeaponType, RESOURCE_STAGE_GADGET, &s_weaponModel);        \
    }                                                                                              \
    Weapon::Item *CreateItem() {                                                                   \
        return new Weapon::Item(RESOURCE_STAGE_GADGET, &s_itemModel);                              \
    }                                                                                              \
    }                                                                                              \
    }                                                                                              \
    DEFINE_STICK_COMMON_TAIL(Variant, GadgetId, 4, 3)

DEFINE_STICK_DEFAULT_1PART(SurvivalKnife, 0x1E, 0x47, 0xFA, 6, 2);
DEFINE_STICK_DEFAULT_1PART(EggSpear, 0x21, 0x34, 0xFD, 6, 3);
DEFINE_STICK_STAGE_1PART(Stick0100, 0x22, 0x3B, 0xFE);
DEFINE_STICK_STAGE_2PART(Stick0200, 0x23, 0x2F, 0x30, 0xFF);
DEFINE_STICK_STAGE_1PART(Stick0201, 0x24, 0x24, 0x100);
DEFINE_STICK_STAGE_1PART(Stick0202, 0x25, 0x4D, 0x101);
DEFINE_STICK_STAGE_2PART(Stick0301, 0x27, 0x32, 0x33, 0x103);
DEFINE_STICK_STAGE_1PART(Stick0302, 0x28, 0x42, 0x104);
DEFINE_STICK_STAGE_1PART(Stick0400, 0x29, 0x4E, 0x105);
DEFINE_STICK_STAGE_2PART(Stick0401, 0x2A, 0x35, 0x36, 0x106);
DEFINE_STICK_STAGE_1PART(Stick0402, 0x2B, 0x24, 0x107);
DEFINE_STICK_STAGE_2PART(Stick0403, 0x2C, 0x2F, 0x30, 0x108);
DEFINE_STICK_STAGE_2PART(Stick0404, 0x2D, 0x34, 0x35, 0x109);
DEFINE_STICK_STAGE_1PART(Stick0501, 0x2F, 0x34, 0x10B);
DEFINE_STICK_STAGE_1PART(Stick0502, 0x30, 0x2A, 0x10C);
DEFINE_STICK_STAGE_2PART(Stick0503, 0x31, 0x4D, 0x4E, 0x10D);
DEFINE_STICK_STAGE_2PART(Stick0504, 0x32, 0x34, 0x35, 0x10E);
DEFINE_STICK_STAGE_1PART(Stick0600, 0x33, 0x35, 0x10F);
DEFINE_STICK_STAGE_1PART(Stick0601, 0x34, 0x4C, 0x110);
DEFINE_STICK_STAGE_1PART(Stick0602, 0x35, 0x4E, 0x111);
DEFINE_STICK_STAGE_2PART(Stick0603, 0x36, 0x4B, 0x4C, 0x112);
DEFINE_STICK_STAGE_1PART(Stick0604, 0x37, 0x4C, 0x113);
DEFINE_STICK_STAGE_1PART(Stick0700, 0x38, 0x4C, 0x114);
