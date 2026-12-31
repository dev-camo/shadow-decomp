/* FootingRoll (class name from RTTI; the gadget's descriptor has the same name): a footing that,
 * once the state of its com id becomes 1, moves back and forth by "MoveLength" with a half-cosine
 * ease and turns about one of its axes (behaviour inferred). File name inferred from the class.
 * Method names marked "(name inferred)" are not original. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include <cmath>
#include "Game/Gadget/Ark/FootingRoll.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/NearZero.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Gadget/SwitchManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Sonicteam::System::Geometry::Line;

const char *FootingRoll::s_name = "FootingRoll";

FootingRoll::FootingRoll(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_state(STATE_WAITING) {
    m_name = s_name;

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_FOOTING_ROLL, CharInfo::CATEGORY_GADGET);
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&FootingRoll::OnCommand, this, _1));

    ReadOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "FOOTINGROLL.BIN");
    m_model->CreateModel(m_params.model, 1);
    m_model->EnableCollisionSetting(m_params.model * 2, m_charInfo);
    m_model->EnableCollisionSetting(m_params.model * 2 + 1, m_charInfo);
}

FootingRoll::~FootingRoll() {}

void FootingRoll::Initialize() {
    RequestResource("FOOTINGROLL.BIN", REQUEST_BIN);
}

void FootingRoll::Finalize() {}

void FootingRoll::Create(SetAdapter *owner) {
    new FootingRoll(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void FootingRoll::UpdateBody(float dt) {
    if (m_state == STATE_WAITING) {
        if (m_comId == 0 || SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_state = STATE_ACTIVE;
        }
    } else if (m_state == STATE_ACTIVE) {
        m_moveTimer += dt;
        switch (m_movePhase) {
        case MOVE_PHASE_MOVING:
            if (m_moveTimer < m_params.moveSec && !IsNearZero(m_params.moveSec)) {
                float phase = m_moveTimer / m_params.moveSec;
                float wave = std::cos(phase * g_pi);
                float fraction = 0.5f * (1.0f - wave);
                Vector3 move(m_params.moveLengthX, m_params.moveLengthY, m_params.moveLengthZ);

                m_owner->GetPosition(&m_charInfo->m_position);
                /* As the argument of operator+=, operator* stays a call in the forward leg. In the
                 * return leg it is inlined, as in the original. */
                if (m_moveDirection == DIRECTION_FORWARD) {
                    m_charInfo->m_position += move * fraction;
                } else {
                    m_charInfo->m_position = m_charInfo->m_position + move * (1.0f - fraction);
                }
            } else {
                m_moveTimer = 0.0f;
                m_movePhase = MOVE_PHASE_PAUSED;
            }
            break;

        case MOVE_PHASE_PAUSED:
            if (m_moveTimer > m_params.movePauseSec) {
                m_moveTimer = 0.0f;
                if (m_moveDirection == DIRECTION_FORWARD) {
                    m_moveDirection = DIRECTION_BACK;
                } else {
                    m_moveDirection = DIRECTION_FORWARD;
                }
                m_movePhase = MOVE_PHASE_MOVING;
            }
            break;
        }

        switch (m_params.rotType) {
        case ROT_TYPE_ONE_WAY:
            m_angle += m_params.rotSpd * dt;
            m_angle = NormalizeAngle(m_angle);
            break;

        case ROT_TYPE_RT: {
            float direction = m_turnDirection == DIRECTION_FORWARD ? 1.0f : -1.0f;

            m_angle += direction * (m_params.rotSpd * dt);
            if (std::fabs(m_angle) > m_params.rotMax) {
                if (m_angle > 0.0f) {
                    m_angle = m_params.rotMax;
                } else {
                    m_angle = -m_params.rotMax;
                }
                if (m_turnDirection == DIRECTION_FORWARD) {
                    m_turnDirection = DIRECTION_BACK;
                } else {
                    m_turnDirection = DIRECTION_FORWARD;
                }
            }
            break;
        }
        }

        UpdateModelMatrix();
    }

    m_model->Update(dt);
}

void FootingRoll::ResetFromOwner(SetAdapter *owner) {
    FootingRollParams previous = m_params;

    ReadOwner(owner);
    if (previous.model != m_params.model) {
        m_model->DeleteAllModels();
        m_model->DisableAllCollisionSettings();
        m_model->CreateModel(m_params.model, 0);
        m_model->EnableCollisionSetting(m_params.model * 2, m_charInfo);
        m_model->EnableCollisionSetting(m_params.model * 2 + 1, m_charInfo);
    }

    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();

    /* Draws debug lines along the move and along the turning axis: the move line in the shared
     * debug colour and the axis line in a colour chosen by the axis (behaviour inferred). */
    Vector3 axis;

    Line moveLine(m_charInfo->m_position,
                  m_charInfo->m_position +
                      Vector3(m_params.moveLengthX, m_params.moveLengthY, m_params.moveLengthZ));

    DrawDebugLine(moveLine, 5.0f, g_defaultDebugColor);

    ColorARGB color(0xFF, 0x00, 0x00, 0x00);

    axis.Set(0.0f, 0.0f, 0.0f);

    switch (m_params.rotAxis) {
    case ROT_AXIS_X:
        color.red = 0xFF;
        axis.x = 1.0f;
        break;

    case ROT_AXIS_Y:
        color.green = 0xFF;
        axis.y = 1.0f;
        break;

    case ROT_AXIS_Z:
        color.blue = 0xFF;
        axis.z = 1.0f;
        break;
    }

    axis = RotateZ(axis, m_charInfo->m_rotation.z);
    axis = RotateX(axis, m_charInfo->m_rotation.x);
    axis = RotateY(axis, m_charInfo->m_rotation.y);
    axis *= 1000.0f;
    Line axisLine(m_charInfo->m_position, m_charInfo->m_position + axis);

    DrawDebugLine(axisLine, 2.0f, color);
}

void FootingRoll::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
    m_params.rotSpd *= g_pi / 180.0f;
    m_params.rotMax *= g_pi / 180.0f;

    m_state = STATE_WAITING;
    m_movePhase = MOVE_PHASE_MOVING;
    m_moveTimer = 0.0f;
    m_moveDirection = DIRECTION_FORWARD;
    m_turnDirection = DIRECTION_FORWARD;
    m_angle = 0.0f;
}

void FootingRoll::UpdateModelMatrix() {
    Matrix34 rotation;

    rotation = g_identityMatrix;
    m_owner->GetRotation(&m_charInfo->m_rotation);
    rotation.RotateY(m_charInfo->m_rotation.y);
    rotation.RotateX(m_charInfo->m_rotation.x);
    rotation.RotateZ(m_charInfo->m_rotation.z);
    switch (m_params.rotAxis) {
    case ROT_AXIS_X:
        rotation.RotateX(m_angle);
        break;

    case ROT_AXIS_Y:
        rotation.RotateY(m_angle);
        break;

    case ROT_AXIS_Z:
        rotation.RotateZ(m_angle);
        break;
    }
    GetRotZXY(&m_charInfo->m_rotation, &rotation);

    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix = matrix * rotation;
    m_model->SetMatrix(&matrix);
}

void FootingRoll::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_SET_TRANSPARENT: {
        SetTransparentCommand &transparent = static_cast<SetTransparentCommand &>(command);

        if (transparent.m_alpha < 1.0f) {
            m_model->SetOpacity(transparent.m_alpha);
        } else {
            m_model->ResetOpacity();
        }
        break;
    }
    }
    command.m_flags |= CharCommand::FLAG_RECEIVED;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "Model 0:Small 1:Large", FootingRoll::MODEL_SMALL, FootingRoll::MODEL_SMALL,
     FootingRoll::MODEL_LARGE, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveLengthX point", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveLengthY point", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveLengthZ point", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveSec", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MovePauseSec", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_UINT32, "RotType 0:OneWay 1:RT", FootingRoll::ROT_TYPE_ONE_WAY,
     FootingRoll::ROT_TYPE_ONE_WAY, FootingRoll::ROT_TYPE_RT, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_UINT32, "RotAxis 0:X 1:Y 2:Z", FootingRoll::ROT_AXIS_X, FootingRoll::ROT_AXIS_X,
     FootingRoll::ROT_AXIS_Z, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "RotSpd deg/sec", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "RotMax(RT Only) deg", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_footingRollGadgetTypeInfo = {
    "FootingRoll",
    FootingRoll::Initialize,
    FootingRoll::Finalize,
    FootingRoll::Create,
    0,
    0,
    0x189F,
    1,
    0,
    10,
    s_paramInfo,
};
