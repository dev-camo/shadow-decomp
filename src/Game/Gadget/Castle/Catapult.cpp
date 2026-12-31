/* The Catapult gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The character info's command handler is a boost::function built with
 * boost::bind(&Catapult::OnCommand, this, _1); its manager, invoker and copy functions come from
 * the boost headers. */
#include "Game/Gadget/Castle/Catapult.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "layout_check.h"

using Sonicteam::System::Geometry::Line;

/* What LaunchChar needs to know about the catapult (name inferred): its character info and its
 * parameters. */
struct CatapultLaunchContext {
    /* 0x0 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x8 */ const Catapult::CatapultParams *m_params;
};
CHECK_SIZEOF(CatapultLaunchContext, 0xC);

/* Launch speeds for the levels 0 to 15; the level in between is interpolated (name inferred). */
static const float s_launchSpeeds[16] = {600.0f,  900.0f,  1200.0f, 1500.0f, 1800.0f, 2100.0f,
                                         2400.0f, 2700.0f, 3000.0f, 3300.0f, 3600.0f, 3900.0f,
                                         4200.0f, 4500.0f, 4800.0f, 5100.0f};

/* Launches user (name inferred): sends it an IgnoreInputCommand with the parameter's time and a
 * ClrVelocityCommand, then a SetVelocityCommand along the catapult's y axis, turned by the
 * character info's rotations and the parameters X and Z, with the speed of the parameter's level;
 * calls GadgetUtility::StartVibration with a weak pointer to user and the preset 5 (the callee
 * ignores the pointer) and sends user a LaunchCommand. Does nothing once the catapult's character
 * info is gone. */
static void LaunchChar(boost::shared_ptr<CharInfo> user, CatapultLaunchContext *context) {
    boost::shared_ptr<GadgetCharInfo> catapultInfo = context->m_charInfo.lock();

    if (!catapultInfo) {
        return;
    }

    user->ReceiveCommand(new Player::IgnoreInputCommand(Player::IgnoreInputCommand::KIND_INPUT,
                                                        context->m_params->noControlTime));
    user->ReceiveCommand(new ClrVelocityCommand(4));

    float level = context->m_params->level;
    int index = (int)level;
    float speed = s_launchSpeeds[index];

    if (index < 15) {
        /* The step to the next entry is formed in a variable of its own in two statements
         * (spelling inferred): the original keeps the entry and the step in one register while
         * the index is converted, and reuses one stack slot for its conversions, which the step
         * written inside the last expression does not give. */
        float step = s_launchSpeeds[index + 1];
        step -= speed;
        speed += step * (level - index);
    }

    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.RotateY(catapultInfo->m_rotation.y);
    matrix.RotateX(catapultInfo->m_rotation.x);
    matrix.RotateZ(catapultInfo->m_rotation.z);
    matrix.RotateX(DegreesToRadians(context->m_params->x));
    matrix.RotateZ(DegreesToRadians(context->m_params->z));

    Vector3 direction(0.0f, 1.0f, 0.0f);

    direction = matrix.TransformPoint(direction);
    direction *= speed;

    user->ReceiveCommand(new SetVelocityCommand(direction, 4));

    GadgetUtility::StartVibration(boost::weak_ptr<CharInfo>(user), 5);

    user->ReceiveCommand(new Player::LaunchCommand(0, 4));
}

namespace Catapult {

const char *Catapult::s_name = "Catapult";

Catapult::Catapult(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_CATAPULT, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);

    m_charInfo->m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit);
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&Catapult::OnCommand, this, _1));

    m_modelIndex = m_params.model;
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "CATAPULT.BIN");
    m_model->CreateModel(m_modelIndex, 0);
    m_model->SetupMotion(m_modelIndex);
    m_model->EnableMotionYMove();
    m_model->EnableCollisionSetting(m_modelIndex, boost::weak_ptr<CharInfo>(m_charInfo),
                                    m_modelIndex);

    UpdateModelMatrix();
}

Catapult::~Catapult() {}

void Catapult::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_READY;
        m_timer = 1.0f;
        break;

    case STATE_READY:
        break;

    case STATE_RIDDEN:
        if (m_flags.Test(FLAG_LAUNCH)) {
            m_model->RequestMotion(m_modelIndex, MOTION_UP);
            m_model->DisableCollisionCallbacks(1.0f);

            if (boost::shared_ptr<CharInfo> user = m_user.lock()) {
                CatapultLaunchContext context;

                context.m_charInfo = m_charInfo;
                context.m_params = &m_params;
                LaunchChar(user, &context);
            }

            m_timer = 1.0f;
            m_state = STATE_RISING;
            m_flags.Reset(FLAG_LAUNCH);
        }
        break;

    case STATE_RISING:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_state = STATE_START;
        }
        break;
    }

    UpdateModelMatrix();
}

void Catapult::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model) {
        if (m_params.model != m_modelIndex) {
            int count = m_model->GetModelCount();

            m_modelIndex = m_params.model;
            if (m_modelIndex < 0) {
                m_modelIndex = 0;
            }
            if (m_modelIndex > count - 1) {
                m_modelIndex = count - 1;
            }

            m_model->DisableAllCollisionSettings();
            m_model->ReleaseAllMotions();
            m_model->DeleteAllModels();
            m_model->CreateModel(m_modelIndex, 0);
            m_model->SetupMotion(m_modelIndex);
            m_model->EnableMotionYMove();
            m_model->EnableCollisionSetting(m_modelIndex, boost::weak_ptr<CharInfo>(m_charInfo),
                                            m_modelIndex);

            m_params.model = m_modelIndex;
            owner->SetParams(&m_params, sizeof(m_params));
        }

        m_model->UpdateMotion();
        m_model->DrawDebug();

        /* Queues a debug line from the origin to (0, 1000000, 0) in the launch frame: the
         * character info's position and rotations, then the parameters X and Z (behaviour
         * inferred). */
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);

        Vector3 start(0.0f, 0.0f, 0.0f);
        Vector3 end(0.0f, 1000000.0f, 0.0f);

        matrix.RotateX(DegreesToRadians(m_params.x));
        matrix.RotateZ(DegreesToRadians(m_params.z));

        start = matrix.TransformPoint(start);
        end = matrix.TransformPoint(end);
        DrawDebugLine(Line(start, end), g_defaultDebugColor);
    }
}

void Catapult::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_state = STATE_START;
}

void Catapult::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
}

void Catapult::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_RIDE:
        if (m_state == STATE_READY || m_state == STATE_RISING) {
            m_flags.Set(FLAG_RIDDEN);
            m_state = STATE_RIDDEN;
            m_model->RequestMotion(m_modelIndex, MOTION_DOWN);
            m_charInfo->SetId(CharInfo::ID_CATAPULT_RIDDEN);
            AudioManager::Instance()->Play(SE_Z5072_CATAPULT1, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }
        break;

    case CharCommand::TYPE_LEAVE:
        if (m_state == STATE_RIDDEN && m_flags.Test(FLAG_RIDDEN)) {
            m_timer = 1.5f;
            m_state = STATE_RISING;
            m_model->EnableCollisionCallbacks();
            m_model->RequestMotion(m_modelIndex, MOTION_UP);
            m_flags.Reset(FLAG_RIDDEN);
            m_charInfo->SetId(CharInfo::ID_CATAPULT);
        }
        break;

    case CharCommand::TYPE_USE:
        if (m_state == STATE_RIDDEN && m_flags.Test(FLAG_RIDDEN)) {
            m_user = static_cast<UseCommand &>(command).m_user;
            m_flags.Set(FLAG_LAUNCH);
            m_flags.Reset(FLAG_RIDDEN);
            m_charInfo->SetId(CharInfo::ID_CATAPULT);
            AudioManager::Instance()->Play(SE_Z5073_CATAPULT2, 0, 0);
        }
        break;
    }
}

} // namespace Catapult

void Catapult::Catapult::Initialize() {
    RequestResource("CATAPULT.BIN", REQUEST_BIN);
}

void Catapult::Catapult::Finalize() {}

void Catapult::Catapult::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new Catapult(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "model", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "level", 0, 0, 0, 0.0f, 0.0f, 15.0f, GetParamName, 0},
    {PARAM_SINGLE, "nocontrol time (sec)", 0, 0, 0, 0.0f, 0.0f, 3600.0f, GetParamName, 0},
    {PARAM_SINGLE, "X", 0, 0, 0, 0.0f, 0.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "Y", 0, 0, 0, 0.0f, 0.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "Z", 0, 0, 0, 0.0f, 0.0f, 360.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_catapultGadgetTypeInfo = {
    "CATAPULT",
    Catapult::Catapult::Initialize,
    Catapult::Catapult::Finalize,
    Catapult::Catapult::Create,
    0,
    0,
    0x1138,
    1,
    0,
    10,
    s_paramInfo,
};
