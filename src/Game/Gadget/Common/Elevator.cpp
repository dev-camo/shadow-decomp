/* The ELEVATOR gadget (class described in Elevator.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The character info's command handler and the model's collision callback are boost::function
 * objects built with boost::bind(&Elevator::method, this, _1); their managers, invokers and copy
 * functions come from the boost headers. */
#include <cstdio>
#include "Game/Gadget/Common/Elevator.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetCallback.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Gadget/GadgetBuilder.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using Sonicteam::System::Geometry::Line;

/* The model file of the elevator. */
static const char *s_modelFile = "ELEVATOR.BIN";

namespace Elevator {

const char *Elevator::s_name = "Elevator";

Elevator::Elevator(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ELEVATOR, CharInfo::CATEGORY_GADGET);
    m_charInfo->m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit);
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&Elevator::OnCommand, this, _1));

    ReadOwner(m_owner);
    m_loadedModelIndex = m_params.model;
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_gadgetData = static_cast<GadgetBuilder::GadgetData *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, s_modelFile));
    if (!GadgetBuilder::HasCrashInfo(m_gadgetData, m_params.model)) {
        Deactivate();
        Finish();
        return;
    }

    SetupModel();
    UpdateModelMatrix();
}

Elevator::~Elevator() {}

void Elevator::UpdateBody(float dt) {
    m_hitFlags.Reset(FLAG_TOUCHED);

    if (m_model) {
        m_model->Update(dt);
    }
    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        if (m_comId > 0) {
            m_state = STATE_WAITING;
        } else {
            m_state = STATE_AT_START;
        }

        if (!m_particleCtrl && m_model) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }
        if (m_particleCtrl) {
            m_particleCtrl->PlayRefExternal(-1);
        }
        break;

    case STATE_WAITING:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            if (m_hitFlags.Test(FLAG_TOUCHED)) {
                m_state = STATE_TO_DESTINATION;
            } else {
                m_state = STATE_AT_START;
            }
        }
        break;

    case STATE_AT_DESTINATION:
        if (IsNearestAway()) {
            m_state = STATE_TO_START;
        }
        break;

    case STATE_TO_DESTINATION: {
        if (IsNearestAway()) {
            m_state = STATE_TO_START;
            break;
        }

        if (m_params.distance < 0.0f) {
            m_charInfo->m_position.y -= dt * (30.0f * m_params.speed);

            float destination = m_start.y + m_params.distance;
            if (m_charInfo->m_position.y < destination) {
                m_charInfo->m_position.y = destination;
                m_state = STATE_AT_DESTINATION;
                AudioManager::Instance()->Play(m_endSound, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            } else {
                AudioManager::Instance()->Play(m_loopSound, 0, this, SE_OPTION_RENEW, 0,
                                               g_loopSoundCount);
            }
        } else {
            m_charInfo->m_position.y += dt * (30.0f * m_params.speed);

            float destination = m_start.y + m_params.distance;
            if (m_charInfo->m_position.y > destination) {
                m_charInfo->m_position.y = destination;
                m_state = STATE_AT_DESTINATION;
                AudioManager::Instance()->Play(m_endSound, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            } else {
                AudioManager::Instance()->Play(m_loopSound, 0, this, SE_OPTION_RENEW, 0,
                                               g_loopSoundCount);
            }
        }
        UpdateModelMatrix();
        break;
    }

    case STATE_TO_START:
        if (m_params.distance < 0.0f) {
            m_charInfo->m_position.y += dt * (30.0f * m_params.speed);

            if (m_charInfo->m_position.y > m_start.y) {
                m_charInfo->m_position.y = m_start.y;
                m_state = STATE_AT_START;
                AudioManager::Instance()->Play(m_endSound, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            } else {
                AudioManager::Instance()->Play(m_loopSound, 0, this, SE_OPTION_RENEW, 0,
                                               g_loopSoundCount);
            }
        } else {
            m_charInfo->m_position.y -= dt * (30.0f * m_params.speed);

            if (m_charInfo->m_position.y < m_start.y) {
                m_charInfo->m_position.y = m_start.y;
                m_state = STATE_AT_START;
                AudioManager::Instance()->Play(m_endSound, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            } else {
                AudioManager::Instance()->Play(m_loopSound, 0, this, SE_OPTION_RENEW, 0,
                                               g_loopSoundCount);
            }
        }
        UpdateModelMatrix();
        break;
    }
}

void Elevator::ResetFromOwner(SetAdapter *owner) {
    s32 loadedModel = m_params.model;

    ReadOwner(owner);
    UpdateModelMatrix();
    if (m_model) {
        if (m_params.model != loadedModel) {
            m_particleCtrl.reset();
            ReleaseModel();
            if (!GadgetBuilder::HasCrashInfo(m_gadgetData, m_params.model)) {
                return;
            }

            m_loadedModelIndex = m_params.model;
            SetupModel();
        }

        Vector3 end(m_charInfo->m_position);
        end.y += m_params.distance;
        DrawDebugLine(Line(m_charInfo->m_position, end), g_defaultDebugColor);

        Vector3 center(m_charInfo->m_position);
        Angle3 rotation = m_charInfo->m_rotation;
        rotation.x += DegreesToRadians(90.0f);
        DrawDebugCylinder(center, 10.0f, m_params.range, rotation, ROTATE_ORDER_XYZ);

        m_model->DrawDebug();
    }
}

void Elevator::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
    m_state = STATE_START;
    m_start = m_charInfo->m_position;
}

void Elevator::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
}

bool Elevator::IsNearestAway() {
    boost::weak_ptr<CharInfo> nearest =
        PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position);

    if (boost::shared_ptr<CharInfo> character = nearest.lock()) {
        Vector3 other(character->m_position);
        Vector3 self(m_charInfo->m_position);

        self.y = 0.0f;
        other.y = 0.0f;

        const Vector3 &difference = other - self;
        if (difference.LengthSquared() >= m_params.range * m_params.range) {
            return true;
        }
    }
    return false;
}

void Elevator::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_RIDE:
        if (m_state == STATE_AT_START || m_state == STATE_TO_START) {
            m_state = STATE_TO_DESTINATION;
        }
        break;
    }
}

void Elevator::SetupModel() {
    m_crashInfo = GadgetBuilder::CreateCrashInfoCtrl(m_gadgetData, m_params.model);
    m_model->CreateModel(m_crashInfo->GetModelName(), 0);

    const char *collisionName = m_crashInfo->GetCollisionName();
    if (collisionName) {
        m_model->EnableCollisionSetting(collisionName, boost::weak_ptr<CharInfo>(m_charInfo));
        m_model->m_collisionCallback =
            ColliDetectCallback(boost::bind(&Elevator::OnCollision, this, _1));
    }

    const char *soundName = m_crashInfo->GetCrashSoundName();

    m_endSound = 0xFFFF;
    m_loopSound = 0xFFFF;
    if (soundName) {
        char name[64];

        sprintf(name, "%s_end", soundName);
        GadgetBuilder::SoundInfo *soundInfo = GadgetBuilder::FindSoundInfo(m_gadgetData, name);
        if (soundInfo) {
            m_endSound = soundInfo->soundId;
        }

        sprintf(name, "%s_loop", soundName);
        soundInfo = GadgetBuilder::FindSoundInfo(m_gadgetData, name);
        if (soundInfo) {
            m_loopSound = soundInfo->soundId;
        }
    }
}

void Elevator::ReleaseModel() {
    m_model->DisableAllCollisionSettings();
    m_model->DeleteAllModels();
    m_crashInfo.reset();
}

void Elevator::OnCollision(ColliDetectArgs &args) {
    if (IsTouchedByPlayer(args)) {
        m_hitFlags.Set(FLAG_TOUCHED);
    }
}

} // namespace Elevator

/* Uses the literal: the original takes the string's address here instead of loading s_modelFile. */
void Elevator::Elevator::Initialize() {
    RequestResource("ELEVATOR.BIN", REQUEST_BIN);
}

void Elevator::Elevator::Finalize() {}

void Elevator::Elevator::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new Elevator(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "model", 0, 0, 65536, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "distance", 0, 0, 0, 10.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "speed", 0, 0, 0, 0.5f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "range", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_elevatorGadgetTypeInfo = {
    "ELEVATOR",
    Elevator::Elevator::Initialize,
    Elevator::Elevator::Finalize,
    Elevator::Elevator::Create,
    0,
    0,
    0x1132,
    1,
    0,
    10,
    s_paramInfo,
};
