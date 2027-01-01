/* SetSeOneShot (class name from RTTI; the gadget's descriptor is "SET_SE_ONESHOT"). File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Gadget/Common/SetSeOneShot.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/CollisionResultList.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

const char *SetSeOneShot::s_name = "SetSeOneShot";

SetSeOneShot::SetSeOneShot(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_SET_SE_ONE_SHOT, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);
    CreateCollision();
}

SetSeOneShot::~SetSeOneShot() {}

void SetSeOneShot::Create(SetAdapter *owner) {
    new SetSeOneShot(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void SetSeOneShot::UpdateBody(float dt) {
    bool active = true;

    if (m_comId != 0 && SwitchManager::Instance()->GetState(m_comId) == 1) {
        active = false;
    }

    if (active) {
        CollisionResultList *hits = m_colli->GetHits();

        if (hits) {
            for (CollisionResultIterator iterator(hits->Begin()); iterator != hits->End();
                 iterator++) {
                boost::shared_ptr<CharInfo> charInfo = CharaColliManagerSingleton::Instance()
                                                           ->GetOwner((*iterator)->GetTarget())
                                                           .lock();

                if (charInfo && charInfo->IsPlayer()) {
                    if (m_params.type == TYPE_CALL_AGAIN) {
                        if (!m_played) {
                            AudioManager::Instance()->Play(m_params.seId, &m_charInfo->m_position,
                                                           0, SE_OPTION_POSITION);
                        }
                        m_played = true;
                        return;
                    } else if (m_params.type == TYPE_ONLY_ONCE) {
                        AudioManager::Instance()->Play(m_params.seId, &m_charInfo->m_position, 0,
                                                       SE_OPTION_POSITION);
                        m_owner->Deactivate();
                        Finish();
                        return;
                    }
                }
            }
        }
    }

    m_played = false;
}

void SetSeOneShot::ResetFromOwner(SetAdapter *owner) {
    SetSeOneShotParams previous = m_params;

    ReadOwner(owner);
    if (m_params.rangeType != previous.rangeType) {
        CreateCollision();
    } else {
        m_colli->SetSize(m_params.colliParam0, m_params.colliParam1, m_params.colliParam2, -2);
    }
    m_colli->DrawDebug();
}

void SetSeOneShot::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
    owner->GetParams(&m_params, sizeof(m_params));
    m_played = false;
}

void SetSeOneShot::CreateCollision() {
    m_colli.reset();

    switch (m_params.rangeType) {
    case RANGE_SPHERE:
        m_colli = CharaColliManagerSingleton::Instance()->CreateSphere(
            m_charInfo, m_params.colliParam0, 0x50100, CULLING_GROUP_SOUND, 0, g_zeroVector);
        break;
    case RANGE_BOX: {
        /* Named: the original builds the half extents before the weak pointer argument. */
        Vector3 halfExtents(m_params.colliParam0, m_params.colliParam1, m_params.colliParam2);

        m_colli = CharaColliManagerSingleton::Instance()->CreateBox(
            m_charInfo, halfExtents, 0x50100, CULLING_GROUP_SOUND, 0, g_zeroVector, g_zeroRotation,
            ROTATE_ORDER_XYZ);
        break;
    }
    case RANGE_CAPSULE:
        m_colli = CharaColliManagerSingleton::Instance()->CreateCapsule(
            m_charInfo, m_params.colliParam2, m_params.colliParam0, 0x50100, CULLING_GROUP_SOUND, 0,
            g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);
        break;
    case RANGE_CYLINDER:
        m_colli = CharaColliManagerSingleton::Instance()->CreateCylinder(
            m_charInfo, m_params.colliParam2, m_params.colliParam0, 0x50100, CULLING_GROUP_SOUND, 0,
            g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);
        break;
    default:
        m_colli.reset();
        break;
    }
}

/* The value labels of "TYPE", "RangeType" and "ColliParam0" to "ColliParam2" (by range type). */
static const char *s_typeLabels[SetSeOneShot::TYPE_COUNT] = {"Type:OnlyOnce", "Type:CallAgain"};
static const char *s_rangeTypeLabels[SetSeOneShot::RANGE_COUNT] = {
    "Range:Sphare", "Range:Box", "Range:Capsule", "Range:Cylinder"};
static const char *s_colliParam0Labels[SetSeOneShot::RANGE_COUNT] = {"Radius", "HalfLengthX",
                                                                     "Radius", "Radius"};
static const char *s_colliParam1Labels[SetSeOneShot::RANGE_COUNT] = {"Not Used", "HalfLengthY",
                                                                     "Not Used", "Not Used"};
static const char *s_colliParam2Labels[SetSeOneShot::RANGE_COUNT] = {"Not Used", "HalfLengthZ",
                                                                     "HalfLength", "HalfLength"};

/* The label callback of every entry of the descriptor's table (name inferred): "SEID" for the first
 * entry, the value's label for "TYPE" and "RangeType", and for the "ColliParam" entries the label
 * for the last "RangeType" value that it labelled. It also keeps the last "TYPE" value, which no
 * label uses. The values index the label arrays unchecked: only the table's limits
 * (TYPE_CALL_AGAIN and RANGE_CYLINDER) keep them in range. */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    static s32 s_type = SetSeOneShot::TYPE_ONLY_ONCE;
    static s32 s_rangeType = RANGE_SPHERE;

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
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_HEX, "SEID", 0, 0, 0xFFFFF, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINT32, "TYPE", SetSeOneShot::TYPE_ONLY_ONCE, SetSeOneShot::TYPE_ONLY_ONCE,
     SetSeOneShot::TYPE_CALL_AGAIN, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINT32, "RangeType", RANGE_SPHERE, RANGE_SPHERE, RANGE_CYLINDER, 0.0f, 0.0f, 0.0f,
     GetParamLabel, 0},
    {PARAM_SINGLE, "ColliParam0", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "ColliParam1", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "ColliParam2", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo g_setSeOneShotGadgetTypeInfo = {
    "SET_SE_ONESHOT", 0, 0, SetSeOneShot::Create, 0, 0, 0x2598, 1, 0, 10, s_paramInfo,
};
