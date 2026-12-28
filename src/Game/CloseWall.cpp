/* CloseWall::SetCloseWall (class name from RTTI; the gadget's descriptor is "CLOSE WALL"): two
 * instances of CLOSEWALL.BIN, each on a character info of its own, that stand half the parameter
 * "width" away from the gadget's position on either side, along its x axis turned by its y
 * rotation. When either character info receives a RideCommand while the gadget waits, the walls
 * move towards the position by "speed" times dt at each update, requesting SE_Z8073_MOVINGWALL_LP,
 * until they are s_closedOffset away from it (behaviour inferred). File name inferred from the
 * class. Method names marked "(name inferred)" are not original. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
/* TNumEdit.h comes before CharaColliBaseCharInfo.h, in the order their names appear in the unit's
 * .rodata (alphabetical order would reverse them). */
#include "Game/TNumEdit.h"
#include "Game/CharCommand.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CloseWall.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

/* The distance from the position at which the walls stop closing (name inferred). */
static const float s_closedOffset = MetersToUnits(4.0f);

namespace CloseWall {

const char *SetCloseWall::s_name = "SetCloseWall";

SetCloseWall::SetCloseWall(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;

    m_charInfo[0] = CreateGadgetCharInfo(CharInfo::ID_CLOSE_WALL, CharInfo::CATEGORY_GADGET);
    m_charInfo[1] = CreateGadgetCharInfo(CharInfo::ID_CLOSE_WALL, CharInfo::CATEGORY_GADGET);

    m_charInfo[0]->PrepareReceiveCommand();
    m_charInfo[0]->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&SetCloseWall::OnCommand, this, _1));
    m_charInfo[1]->PrepareReceiveCommand();
    m_charInfo[1]->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&SetCloseWall::OnCommand, this, _1));

    ReadOwner(owner);

    m_model[0] = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "CLOSEWALL.BIN");
    m_model[0]->CreateModel(0, 0);
    m_model[1] = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "CLOSEWALL.BIN");
    m_model[1]->CreateModel(0, 0);

    m_model[0]->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo[0]));
    m_model[1]->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo[1]));

    UpdateModelMatrices();
}

SetCloseWall::~SetCloseWall() {}

void SetCloseWall::UpdateBody(float dt) {
    if (m_model[0].get() != 0) {
        m_model[0]->Update(dt);
    }
    if (m_model[1].get() != 0) {
        m_model[1]->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_WAIT;
        break;

    case STATE_WAIT:
        break;

    case STATE_CLOSING: {
        m_offset -= m_params.speed * dt;
        if (m_offset <= s_closedOffset) {
            m_offset = s_closedOffset;
            m_state = STATE_CLOSED;
        }

        /* The same placement as in ReadOwner. The original has these calls in place in both
         * functions; an inline member function holding them is not expanded at -inline level=1
         * (the constructors and operator-> calls inside it are at the inline depth limit). */
        Matrix34 rotation;

        rotation.SetIdentity();
        rotation.RotateY(m_rotation.y);

        Vector3 axis(1.0f, 0.0f, 0.0f);

        axis = rotation * axis;
        axis *= m_offset;

        m_charInfo[0]->m_position = m_position - axis;
        m_charInfo[1]->m_position = m_position + axis;

        AudioManager::Instance()->Play(SE_Z8073_MOVINGWALL_LP, 0, this, SE_OPTION_RENEW, 0, 2);
        break;
    }

    case STATE_CLOSED:
        break;
    }

    UpdateModelMatrices();
}

void SetCloseWall::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrices();
}

void SetCloseWall::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_position);
    owner->GetRotation(&m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));

    m_state = STATE_START;
    m_offset = 0.5f * m_params.width;

    Matrix34 rotation;

    rotation.SetIdentity();
    rotation.RotateY(m_rotation.y);

    Vector3 axis(1.0f, 0.0f, 0.0f);

    axis = rotation * axis;
    axis *= m_offset;

    m_charInfo[0]->m_position = m_position - axis;
    m_charInfo[1]->m_position = m_position + axis;

    m_charInfo[0]->m_rotation = m_rotation;
    m_charInfo[1]->m_rotation = m_rotation;
}

void SetCloseWall::UpdateModelMatrices() {
    Matrix34 matrix;
    Matrix34 matrix2;

    if (m_model[0].get() != 0) {
        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo[0]->m_position);
        matrix.RotateY(m_charInfo[0]->m_rotation.y);
        m_model[0]->SetMatrix(&matrix);
    }
    if (m_model[1].get() != 0) {
        matrix2 = g_identityMatrix;
        matrix2.Translate(m_charInfo[1]->m_position);
        matrix2.RotateY(m_charInfo[1]->m_rotation.y);
        m_model[1]->SetMatrix(&matrix2);
    }
}

void SetCloseWall::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_RIDE:
        if (m_state == STATE_WAIT) {
            m_state = STATE_CLOSING;
        }
        break;
    }
}

} // namespace CloseWall

void CloseWall::SetCloseWall::Initialize() {
    RequestResource("CLOSEWALL.BIN", REQUEST_BIN);
}

void CloseWall::SetCloseWall::Finalize() {}

void CloseWall::SetCloseWall::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new SetCloseWall(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "width", 0, 0, 0, 40.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "speed", 0, 0, 0, 4.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_closeWallGadgetTypeInfo = {
    "CLOSE WALL",
    CloseWall::SetCloseWall::Initialize,
    CloseWall::SetCloseWall::Finalize,
    CloseWall::SetCloseWall::Create,
    0,
    0,
    0x1773,
    1,
    0,
    10,
    s_paramInfo,
};
