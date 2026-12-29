/* SetSeLoop (class name from RTTI; the gadget's descriptor is "SET_SE_LOOP"). File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
/* Matching workaround: TNumEdit.h and CharaColliBaseCharInfo.h are included for the RTTI data that
 * their never-called stand-in functions emit (see TNumEdit.h); this file uses neither class.
 * TNumEdit.h comes first, in the order their names appear in the unit's .data, .sdata and .rodata.
 * Revisit when the original inline functions behind that data are found. */
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/SetSeLoop.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MinMax.h"
#include "Game/AudioManager.h"
#include "Game/NearZero.h"
#include "Game/CharaColliManager.h"
#include "Game/CollisionResultList.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "boost/weak_ptr.hpp"
#include <cmath>

using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

const char *SetSeLoop::s_name = "SetSeLoop";

SetSeLoop::SetSeLoop(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_SET_SE_LOOP, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);
    CreateCollision();
}

SetSeLoop::~SetSeLoop() {}

void SetSeLoop::Create(SetAdapter *owner) {
    new SetSeLoop(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void SetSeLoop::UpdateBody(float dt) {
    CollisionResultList *hits = m_probe->GetHits();

    if (hits != 0) {
        for (CollisionResultIterator iterator(hits->Begin()); iterator != hits->End(); iterator++) {
            boost::shared_ptr<CharInfo> charInfo =
                CharaColliManagerSingleton::Instance()->GetOwner((*iterator)->GetTarget()).lock();

            if (charInfo.get() != 0 && charInfo->IsPlayer()) {
                if (m_params.type == TYPE_FLAT_DAMPING) {
                    /* The distance fraction: 0 at the centre of a sphere or on the middle
                     * plane of a box or cylinder, 1 at the radius or at either end of the axis
                     * and beyond (see the class comment for the degenerate cases). */
                    float distance;

                    if (m_params.rangeType == RANGE_SPHERE) {
                        float length = (charInfo->m_position - m_charInfo->m_position).Length();

                        distance =
                            IsNearZero(m_params.colliParam0) ? 1.0f : length / m_params.colliParam0;
                        distance = Clamp(distance, 0.0f, 1.0f);
                    } else {
                        float fraction;

                        GetClosestPointOnSegment(&fraction, &m_segment, &charInfo->m_position);
                        fraction = Clamp(fraction, 0.0f, 1.0f);
                        distance = 2.0f * std::fabs(fraction - 0.5f);
                    }

                    if (distance <= m_params.dampingRate ||
                        IsNearEqual(m_params.dampingRate, 1.0f)) {
                        AudioManager::Instance()->Play(m_params.seId, 0, this, SE_OPTION_RENEW, 0,
                                                       2);
                    } else {
                        /* From 0 at "DampingRate" down to -128 at the range's edge: truncated to an
                         * integer, clamped, then narrowed to a signed byte. The divisor is not 0: a
                         * "DampingRate" of 1 (as IsNearEqual judges it) takes the branch above. */
                        s32 volume = -128.0f * ((distance - m_params.dampingRate) /
                                                (1.0f - m_params.dampingRate));

                        volume = Clamp<s32>(volume, -128, 0);
                        /* The original narrows the clamped value before it fetches the sound
                         * manager, so the byte is a named value (written in the call, the
                         * conversion follows the manager call). */
                        s8 level = volume;

                        AudioManager::Instance()->Play(m_params.seId, 0, this, SE_OPTION_RENEW,
                                                       level, 2);
                    }
                } else {
                    AudioManager::Instance()->Play(m_params.seId, &m_charInfo->m_position, this,
                                                   SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);
                }
            }
        }
    }
}

void SetSeLoop::ResetFromOwner(SetAdapter *owner) {
    SetSeLoopParams previous = m_params;

    ReadOwner(owner);
    if (m_params.rangeType != previous.rangeType) {
        CreateCollision();
    } else {
        m_probe->SetSize(m_params.colliParam0, -2, m_params.colliParam1, m_params.colliParam2);
    }
    DrawRange();
}

void SetSeLoop::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));

    if (m_params.rangeType == RANGE_PARAM_CYLINDER) {
        m_params.rangeType = RANGE_CYLINDER;
    }

    if (m_params.type == TYPE_FLAT_DAMPING && m_params.rangeType != RANGE_SPHERE) {
        /* Named: with -m_params.colliParam2 and m_params.colliParam2 written in the two
         * constructors, the three floats get other registers than in the original. */
        float halfLength = m_params.colliParam2;
        Vector3 start(0.0f, 0.0f, -halfLength);
        Vector3 end(0.0f, 0.0f, halfLength);
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        m_segment.start = matrix * start;
        m_segment.end = matrix * end;
    } else {
        m_segment.start.Clear();
        m_segment.end.Clear();
    }
}

void SetSeLoop::CreateCollision() {
    m_probe.reset();

    switch (m_params.rangeType) {
    case RANGE_SPHERE:
        m_probe = CharaColliManagerSingleton::Instance()->CreateSphere(
            m_charInfo, m_params.colliParam0, 0x50100, CULLING_GROUP_SOUND, 0, g_zeroVector);
        break;
    case RANGE_BOX: {
        Vector3 halfExtents(m_params.colliParam0, m_params.colliParam1, m_params.colliParam2);

        m_probe = CharaColliManagerSingleton::Instance()->CreateBox(
            m_charInfo, halfExtents, 0x50100, CULLING_GROUP_SOUND, 0, g_zeroVector, g_zeroRotation,
            ROTATE_ORDER_XYZ);
        break;
    }
    case RANGE_CYLINDER:
        m_probe = CharaColliManagerSingleton::Instance()->CreateCylinder(
            m_charInfo, m_params.colliParam2, m_params.colliParam0, 0x50100, CULLING_GROUP_SOUND, 0,
            g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);
        break;
    default:
        m_probe.reset();
        break;
    }
}

void SetSeLoop::DrawRange() {
    m_probe->DrawDebug();

    if (m_params.type == TYPE_FLAT_DAMPING) {
        ColorARGB color = g_colorMagenta;

        color.alpha = 0x80;
        switch (m_params.rangeType) {
        case RANGE_SPHERE:
            DrawDebugSphere(m_charInfo->m_position, color,
                            m_params.colliParam0 * m_params.dampingRate);
            break;
        case RANGE_BOX: {
            Vector3 halfSize(m_params.colliParam0, m_params.colliParam1,
                             m_params.colliParam2 * m_params.dampingRate);

            DrawDebugBox(m_charInfo->m_position, halfSize, m_charInfo->m_rotation, color,
                         ROTATE_ORDER_ZXY);
            break;
        }
        case RANGE_CYLINDER:
            DrawDebugCylinder(m_charInfo->m_position, m_charInfo->m_rotation, color,
                              ROTATE_ORDER_ZXY, m_params.colliParam2 * m_params.dampingRate,
                              m_params.colliParam0);
            break;
        }
    }
}

/* The value labels of "TYPE", "RangeType", "ColliParam0" to "ColliParam2" (by range type) and
 * "DampingRate" (by type). */
static const char *s_typeLabels[SetSeLoop::TYPE_COUNT] = {"Type:FlatDamping", "Type:PanCtrl"};
static const char *s_rangeTypeLabels[3] = {"Range:Sphare", "Range:Box", "Range:Cylinder"};
static const char *s_colliParam0Labels[3] = {"Radius", "HalfLengthX", "Radius"};
static const char *s_colliParam1Labels[3] = {"Not Used", "HalfLengthY", "Not Used"};
static const char *s_colliParam2Labels[3] = {"Not Used", "HalfLengthZ", "HalfLength"};
static const char *s_dampingRateLabels[SetSeLoop::TYPE_COUNT] = {"FlatDampingRate(0-1)",
                                                                 "Not Used"};

/* The label callback of every entry of the descriptor's table (name inferred): "SEID" for the first
 * entry, the value's label for "TYPE" and "RangeType", and for the other entries the label for the
 * last "TYPE" or "RangeType" value that it labelled. The values index the label arrays unchecked:
 * only the table's limits (TYPE_PAN_CTRL and RANGE_PARAM_CYLINDER) keep them in range. */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    static s32 s_type = SetSeLoop::TYPE_FLAT_DAMPING;
    static s32 s_rangeType = SetSeLoop::RANGE_SPHERE;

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
    {PARAM_HEX, "SEID", 0, 0, 0xFFFFF, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINT32, "TYPE", SetSeLoop::TYPE_FLAT_DAMPING, SetSeLoop::TYPE_FLAT_DAMPING,
     SetSeLoop::TYPE_PAN_CTRL, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINT32, "RangeType", SetSeLoop::RANGE_SPHERE, SetSeLoop::RANGE_SPHERE,
     SetSeLoop::RANGE_PARAM_CYLINDER, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "ColliParam0", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "ColliParam1", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "ColliParam2", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "DampingRate", 0, 0, 0, 0.5f, 0.0f, 1.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo g_setSeLoopGadgetTypeInfo = {
    "SET_SE_LOOP", 0, 0, SetSeLoop::Create, 0, 0, 0x2597, 1, 0, 10, s_paramInfo,
};
