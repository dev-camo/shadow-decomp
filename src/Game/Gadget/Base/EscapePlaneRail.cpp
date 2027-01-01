/* EscapePlaneRail::EscapePlaneRail (class name from RTTI; the gadget's descriptor is "PLANE RAIL"):
 * a gadget, in the namespace EscapePlaneRail, that shows the ESCAPEPLANERAIL.BIN model. It waits
 * until the switch of its com id is on, then moves down at the parameter "speed" until it has
 * dropped by the parameter "dist" (behaviour inferred). File name inferred from the class. Method
 * names marked "(name inferred)" are not original. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "layout_check.h"

using Sonicteam::System::Geometry::Line;

static const char *s_modelFile = "ESCAPEPLANERAIL.BIN";

/* The gadget parameters in the order of the descriptor's table below. */
struct EscapePlaneRailParams {
    EscapePlaneRailParams() : dist(0.0f), speed(0.0f) {}

    /* 0x0 */ float dist;  /* how far the rail drops */
    /* 0x4 */ float speed; /* the drop speed, per second */
};
CHECK_SIZEOF(EscapePlaneRailParams, 0x8);

namespace EscapePlaneRail {

class EscapePlaneRail : public Gadget {
  public:
    /* Wait/drop state values (names inferred). */
    enum State { STATE_WAIT = 0, STATE_DROP = 1, STATE_DOWN = 2 };

    EscapePlaneRail(Task *parent, SetAdapter *owner);
    virtual ~EscapePlaneRail();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Gadget type hooks (names inferred). */
    static void Initialize();
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation, parameters and com id into the gadget (name
     * inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info's matrix (name inferred). */
    void UpdateModelMatrix();
    /* Lowers the character info by speed * dt, stopping at dist below the start; returns true
     * once it is there (name inferred). */
    bool StepDown(float dt);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ EscapePlaneRailParams m_params;
    /* 0x48 */ State m_state;
    /* 0x4C */ s32 m_comId; /* the owner's com id (SetAdapter::GetComId) */
    /* 0x50 */ Vector3 m_startPosition;
    /* 0x5C */ u32 field_0x5C; /* in the allocation size (0x60); no code here touches it */
};
CHECK_SIZEOF(EscapePlaneRail, 0x60);

const char *EscapePlaneRail::s_name = "EscapePlaneRail";

EscapePlaneRail::EscapePlaneRail(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ESCAPE_PLANE_RAIL, CharInfo::CATEGORY_GADGET);
    CopyFromOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_model->CreateModel(0, 0);
    UpdateModelMatrix();
}

EscapePlaneRail::~EscapePlaneRail() {}

void EscapePlaneRail::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_WAIT:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_state = STATE_DROP;
        }
        break;
    case STATE_DROP:
        if (StepDown(dt)) {
            m_state = STATE_DOWN;
        }
        UpdateModelMatrix();
        break;
    case STATE_DOWN:
        break;
    }
}

void EscapePlaneRail::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();

    /* Draws the path of the drop. */

    Vector3 start = m_startPosition;
    Vector3 end = start;
    end.y -= m_params.dist;

    Line path(start, end);

    DrawDebugLine(path, g_defaultDebugColor);
}

void EscapePlaneRail::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
    m_startPosition = m_charInfo->m_position;
    m_state = STATE_WAIT;
}

void EscapePlaneRail::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        m_charInfo->GetMatrix(&matrix);
        m_model->SetMatrix(&matrix);
    }
}

bool EscapePlaneRail::StepDown(float dt) {
    float bottom = m_startPosition.y - m_params.dist;

    m_charInfo->m_position.y -= m_params.speed * dt;

    if (m_charInfo->m_position.y < bottom) {
        m_charInfo->m_position.y = bottom;
        return true;
    }
    return false;
}

} // namespace EscapePlaneRail

void EscapePlaneRail::EscapePlaneRail::Initialize() {
    RequestResource(s_modelFile, REQUEST_BIN);
}

void EscapePlaneRail::EscapePlaneRail::Finalize() {}

void EscapePlaneRail::EscapePlaneRail::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new EscapePlaneRail(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "dist", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "speed", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

/* Descriptor for the "PLANE RAIL" gadget type (name inferred). */
GadgetTypeInfo g_escapePlaneRailGadgetTypeInfo = {
    "PLANE RAIL",
    EscapePlaneRail::EscapePlaneRail::Initialize,
    EscapePlaneRail::EscapePlaneRail::Finalize,
    EscapePlaneRail::EscapePlaneRail::Create,
    0,
    0,
    0x13F3,
    1,
    0,
    10,
    s_paramInfo,
};
