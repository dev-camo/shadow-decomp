/* SetSeLoop (class name from RTTI; the gadget's descriptor is "SET_SE_LOOP"). File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
/* Matching workaround: TNumEdit.h and CharaColliBaseCharInfo.h are included for the RTTI data that
 * their never-called stand-in functions emit (see TNumEdit.h); this file uses neither class.
 * TNumEdit.h comes first, in the order their names appear in the unit's .data, .sdata and .rodata.
 * Revisit when the original inline functions behind that data are found. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/SetSeLoop.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::Collision::CollisionResultList;

const char *SetSeLoop::s_name = "SetSeLoop";

SetSeLoop::SetSeLoop(Task *parent, UnkGadgetOwner_800C9CD0 *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = fn_8015CD90(0x96, 4);
    ReadOwner(owner);
    CreateCollision();
}

SetSeLoop::~SetSeLoop() {}

void SetSeLoop::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new SetSeLoop(UnkTaskManager_8001C4F8::Instance()->GetLayer(11), owner);
}

void SetSeLoop::UpdateBody(float dt) {
    CollisionResultList *hits = m_probe->GetHits();

    if (hits != 0) {
        for (UnkProbeIterator_80027374 iterator(hits->fn_8001EE04());
             iterator != hits->fn_8001EDEC(); fn_80027374(&iterator, 0)) {
            boost::shared_ptr<CharInfo> charInfo =
                fn_800C4568(WorldSingleton::Instance(), fn_800587A0(&iterator.node->target)).lock();

            if (charInfo.get() != 0 && charInfo->fn_80078B4C()) {
                if (m_params.type == 0) {
                    /* The distance fraction: 0 at the centre of a sphere or on the middle
                     * plane of a box or cylinder, 1 at the radius or at either end of the axis
                     * and beyond (see the class comment for the degenerate cases). */
                    float distance;

                    if (m_params.rangeType == 0) {
                        float length = fn_8040CF50(charInfo->m_position - m_charInfo->m_position);

                        distance = fn_8000A950(m_params.colliParam0)
                                       ? 1.0f
                                       : length / m_params.colliParam0;
                        distance = fn_80070460(distance, 0.0f, 1.0f);
                    } else {
                        float fraction;

                        fn_8040FC78(&fraction, &m_segment, &charInfo->m_position);
                        fraction = fn_80070460(fraction, 0.0f, 1.0f);
                        distance = 2.0f * fn_8000A980(fraction - 0.5f);
                    }

                    if (distance <= m_params.dampingRate ||
                        fn_801C455C(m_params.dampingRate, 1.0f)) {
                        fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), m_params.seId, 0,
                                    this, 2, 0, 2);
                    } else {
                        /* From 0 at "DampingRate" down to -128 at the range's edge: truncated
                         * to an integer, clamped, then narrowed to a signed byte. The divisor is
                         * not 0: a "DampingRate" of 1 (as fn_801C455C judges it) takes the
                         * branch above. */
                        s32 volume = -128.0f * ((distance - m_params.dampingRate) /
                                                (1.0f - m_params.dampingRate));

                        volume = fn_8016F21C(volume, -128, 0);
                        /* The original narrows the clamped value before it fetches the sound
                         * manager, so the byte is a named value (written in the call, the
                         * conversion follows the manager call). */
                        s8 level = volume;

                        fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), m_params.seId, 0,
                                    this, 2, level, 2);
                    }
                } else {
                    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), m_params.seId,
                                &m_charInfo->m_position, this, 3, 0, 2);
                }
            }
        }
    }
}

void SetSeLoop::ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner) {
    SetSeLoopParams previous = m_params;

    ReadOwner(owner);
    if (m_params.rangeType != previous.rangeType) {
        CreateCollision();
    } else {
        m_probe->SetSize(m_params.colliParam0, -2, m_params.colliParam1, m_params.colliParam2);
    }
    DrawRange();
}

void SetSeLoop::ReadOwner(UnkGadgetOwner_800C9CD0 *owner) {
    fn_800C9F14(owner, &m_charInfo->m_position);
    fn_800C9ED4(owner, &m_charInfo->m_rotation);
    fn_800C9DBC(owner, &m_params, sizeof(m_params));

    if (m_params.rangeType == 2) {
        m_params.rangeType = 3;
    }

    if (m_params.type == 0 && m_params.rangeType != 0) {
        /* Named: with -m_params.colliParam2 and m_params.colliParam2 written in the two
         * constructors, the three floats get other registers than in the original. */
        float halfLength = m_params.colliParam2;
        Fn8040Vector3 start(0.0f, 0.0f, -halfLength);
        Fn8040Vector3 end(0.0f, 0.0f, halfLength);
        Fn8040Matrix34 matrix;

        fn_8040C148(&matrix, &lbl_805E0720);
        fn_8040B59C(&matrix, m_charInfo->m_position);
        fn_8040B848(&matrix, m_charInfo->m_rotation.y);
        fn_8040B884(&matrix, m_charInfo->m_rotation.x);
        fn_8040B80C(&matrix, m_charInfo->m_rotation.z);
        m_segment.start = matrix * start;
        m_segment.end = matrix * end;
    } else {
        fn_8040CE60(&m_segment.start);
        fn_8040CE60(&m_segment.end);
    }
}

void SetSeLoop::CreateCollision() {
    m_probe.reset();

    switch (m_params.rangeType) {
    case 0:
        m_probe = fn_800C7DEC(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(m_charInfo),
                              m_params.colliParam0, 0x50100, 0x10, 0, &lbl_805E07A0);
        break;
    case 1: {
        Fn8040Vector3 halfExtents(m_params.colliParam0, m_params.colliParam1, m_params.colliParam2);

        m_probe = fn_800C7C34(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(m_charInfo),
                              halfExtents, 0x50100, 0x10, 0, &lbl_805E07A0, &lbl_805E07B8, 0);
        break;
    }
    case 3:
        m_probe = fn_800C7A84(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(m_charInfo),
                              m_params.colliParam2, m_params.colliParam0, 0x50100, 0x10, 0,
                              &lbl_805E07A0, &lbl_805E07B8, 0);
        break;
    default:
        m_probe.reset();
        break;
    }
}

void SetSeLoop::DrawRange() {
    m_probe->UnkSlot26();

    if (m_params.type == 0) {
        UnkDebugColor_802E0E84 color = lbl_805F1378;

        color.field_0x0 = 0x80;
        switch (m_params.rangeType) {
        case 0:
            fn_802E0E84(&m_charInfo->m_position, color,
                        m_params.colliParam0 * m_params.dampingRate);
            break;
        case 1: {
            Fn8040Vector3 halfSize(m_params.colliParam0, m_params.colliParam1,
                                   m_params.colliParam2 * m_params.dampingRate);

            fn_802E0D94(&m_charInfo->m_position, &halfSize, &m_charInfo->m_rotation, color, 2);
            break;
        }
        case 3:
            fn_802E0B7C(&m_charInfo->m_position, &m_charInfo->m_rotation, color, 2,
                        m_params.colliParam2 * m_params.dampingRate, m_params.colliParam0);
            break;
        }
    }
}

/* The value labels of "TYPE", "RangeType", "ColliParam0" to "ColliParam2" (by range type) and
 * "DampingRate" (by type). */
static const char *s_typeLabels[2] = {"Type:FlatDamping", "Type:PanCtrl"};
static const char *s_rangeTypeLabels[3] = {"Range:Sphare", "Range:Box", "Range:Cylinder"};
static const char *s_colliParam0Labels[3] = {"Radius", "HalfLengthX", "Radius"};
static const char *s_colliParam1Labels[3] = {"Not Used", "HalfLengthY", "Not Used"};
static const char *s_colliParam2Labels[3] = {"Not Used", "HalfLengthZ", "HalfLength"};
static const char *s_dampingRateLabels[2] = {"FlatDampingRate(0-1)", "Not Used"};

/* The label callback of every entry of the descriptor's table: "SEID" for the first entry, the
 * value's label for "TYPE" and "RangeType", and for the other entries the label for the last
 * "TYPE" or "RangeType" value that it labelled (behaviour inferred). The values index the label
 * arrays unchecked: only the table's limits (1 and 2) keep them in range. */
static const char *fn_8033C5DC(UnkParamCursor_800CBC20 *cursor) {
    static s32 s_type = 0;
    static s32 s_rangeType = 0;

    if (cursor->m_index == 0) {
        return "SEID";
    } else if (cursor->m_index == 1) {
        s_type = cursor->m_value;
        return s_typeLabels[s_type];
    } else if (cursor->m_index == 2) {
        s_rangeType = cursor->m_value;
        return s_rangeTypeLabels[s_rangeType];
    } else if (cursor->m_index == 3) {
        return s_colliParam0Labels[s_rangeType];
    } else if (cursor->m_index == 4) {
        return s_colliParam1Labels[s_rangeType];
    } else if (cursor->m_index == 5) {
        return s_colliParam2Labels[s_rangeType];
    } else if (cursor->m_index == 6) {
        return s_dampingRateLabels[s_type];
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {3, "SEID", 0, 0, 0xFFFFF, 0.0f, 0.0f, 0.0f, fn_8033C5DC, 0},
    {1, "TYPE", 0, 0, 1, 0.0f, 0.0f, 0.0f, fn_8033C5DC, 0},
    {1, "RangeType", 0, 0, 2, 0.0f, 0.0f, 0.0f, fn_8033C5DC, 0},
    {4, "ColliParam0", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_8033C5DC, 0},
    {4, "ColliParam1", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_8033C5DC, 0},
    {4, "ColliParam2", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_8033C5DC, 0},
    {4, "DampingRate", 0, 0, 0, 0.5f, 0.0f, 1.0f, fn_8033C5DC, 0},
    {0},
};

GadgetTypeInfo lbl_8055D858 = {
    "SET_SE_LOOP", 0, 0, SetSeLoop::Create, 0, 0, 0x2597, 1, 0, 10, s_paramInfo,
};
