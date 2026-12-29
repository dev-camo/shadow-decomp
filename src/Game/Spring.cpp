/* Spring::Spring (class name from RTTI; the gadget's descriptor is "SPRING"): a spring that, when a
 * character touches it, takes the character's control for a time, turns it and launches it along
 * the spring's turned y axis with a speed that the parameter "level" selects (behaviour inferred).
 * A BindCommand sent to its character info turns the launching off, a ReleaseCommand on (inferred).
 * File name inferred from the class. Method names marked "(name inferred)" are not original.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
/* Matching workaround: the unit's .data holds the base lists of the type records of TNumEdit's
 * and CharaColliBase's derived classes, which these two headers emit through their stand-in
 * inline functions (see TNumEdit.h). TNumEdit.h comes before CharaColliBaseCharInfo.h, in the
 * order their names appear in the unit's .rodata. Revisit when the original inline functions or
 * their real callers are recovered. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetCallback.h"
#include "Game/Spring.h"
#include "Game/AngleConversion.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/CharCommonCommand.h"
#include "Game/PlayerCommand.h"
#include "Game/GadgetCharCollision.h"
#include "Game/GadgetUtility.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using Sonicteam::System::Geometry::Line;

/* What LaunchChar needs to know about the spring (name inferred): the handle that remembers the
 * characters already dealt with, the spring's character info, its parameters and its position, and,
 * as output, whether anybody was launched. */
struct SpringHitContext {
    SpringHitContext() : m_params(0), m_position(0), m_hit(false) {}

    /* 0x00 */ boost::shared_ptr<GadgetUtility::Watcher> m_watcher;
    /* 0x08 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x10 */ const Spring::SpringParams *m_params;
    /* 0x14 */ const Vector3 *m_position;
    /* 0x18 */ bool m_hit;
};
CHECK_SIZEOF(SpringHitContext, 0x1C);

/* Launch speeds for the levels 0 to 15; the level in between is interpolated (name inferred). */
static const float s_launchSpeeds[16] = {150.0f,  300.0f,  450.0f,  600.0f,  750.0f,  900.0f,
                                         1050.0f, 1200.0f, 1350.0f, 1500.0f, 1650.0f, 1800.0f,
                                         1950.0f, 2100.0f, 2250.0f, 2400.0f};

/* Launches a player or NPC that touches the spring (name inferred), unless the character has been
 * dealt with: sends it the commands that take its control for a time, place it at the spring, turn
 * it and launch it. */
static void LaunchChar(boost::shared_ptr<CharInfo> hit, void *arg) {
    SpringHitContext *context = static_cast<SpringHitContext *>(arg);

    boost::shared_ptr<GadgetCharInfo> springInfo = context->m_charInfo.lock();

    if (springInfo.get() == 0) {
        return;
    }

    if (context->m_watcher->Check(boost::weak_ptr<CharInfo>(hit))) {
        return;
    }

    hit->ReceiveCommand(new SpringCommand());
    hit->ReceiveCommand(new Player::IgnoreInputCommand(
        Player::IgnoreInputCommand::KIND_ACCELERATION, context->m_params->noControlTime));
    hit->ReceiveCommand(new Player::CancelBehaviorCommand(4));
    hit->ReceiveCommand(new ClrVelocityCommand(4));
    hit->ReceiveCommand(new SetPositionCommand(*context->m_position, 4));

    /* The angles the character is turned to: those of the forward (0, 0, -1) and up (0, 1, 0)
     * directions in the spring's frame turned a further quarter turn about its x axis (behaviour
     * inferred). */
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.RotateY(springInfo->m_rotation.y);
    matrix.RotateX(springInfo->m_rotation.x);
    matrix.RotateZ(springInfo->m_rotation.z);
    matrix.RotateX(DegreesToRadians(90.0f));

    Vector3 upTurned = matrix * Vector3(0.0f, 1.0f, 0.0f);

    Vector3 forwardTurned = matrix * Vector3(0.0f, 0.0f, -1.0f);

    hit->ReceiveCommand(
        new SetAngleCommand(ForwardUpToRotationZXY(forwardTurned, upTurned), ROTATE_ORDER_ZXY, 4));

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

    /* The launch direction: the spring's y axis turned by its x and z rotations. */
    Matrix34 launchMatrix;

    launchMatrix = g_identityMatrix;
    launchMatrix.RotateX(springInfo->m_rotation.x);
    launchMatrix.RotateZ(springInfo->m_rotation.z);

    Vector3 direction(0.0f, 1.0f, 0.0f);
    direction = launchMatrix * direction;
    direction *= speed;

    hit->ReceiveCommand(new SetVelocityCommand(direction, 4));
    hit->ReceiveCommand(new Player::LaunchCommand(0, 4));

    GadgetUtility::StartVibration(boost::weak_ptr<CharInfo>(hit), 5);

    AudioManager::Instance()->Play(SE_SY15_SPRING, 0, 0);
    context->m_hit = true;
}

namespace Spring {

const char *Spring::s_name = "Spring";

Spring::Spring(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_params, sizeof(m_params));

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_SPRING, CharInfo::CATEGORY_GADGET, "Spring");
    m_charInfo->m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit);
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&Spring::OnCommand, this, _1));

    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, "SPRING.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col0", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->m_collisionCallback = ColliDetectCallback(boost::bind(&Spring::OnCollision, this, _1));
    m_model->SetupMotion("motion0");
    m_model->EnableMotionYMove();

    m_position.Clear();
    m_object = Target::Create(Target::Status::Homing);

    ReadOwner(m_owner);
    UpdateModelMatrix();
    m_watcher = GadgetUtility::CreateWatcher();
}

Spring::~Spring() {
    GadgetUtility::ReleaseWatcher(m_watcher);
    Target::Release(m_object);
}

void Spring::UpdateBody(float dt) {
    if (m_watcher.get() != 0) {
        m_watcher->Update(dt);
    }

    if (m_model.get() != 0) {
        m_model->Update(dt);
    }

    UpdateModelMatrix();
}

void Spring::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model.get() != 0) {
        m_model->UpdateMotion();
        m_model->DrawDebug();

        /* Queues a debug line from (0, 10, 0) to (0, 1000000, 0) in the spring's frame: its
         * position, turned by its x and z rotations (behaviour inferred). */
        Vector3 start(0.0f, 10.0f, 0.0f);
        Vector3 end(0.0f, 1000000.0f, 0.0f);
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        start = matrix * start;
        end = matrix * end;
        DrawDebugLine(Line(start, end), g_defaultDebugColor);
    }
}

void Spring::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_flags.Clear();
    m_flags.Set(FLAG_ENABLED);
}

void Spring::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        m_model->SetMatrix(&matrix);

        Vector3 top(0.0f, 10.0f, 0.0f);

        m_position = matrix * top;

        if (m_object.get() != 0) {
            m_object->SetPosition(m_position);
        }
    }
}

void Spring::OnCollision(ColliDetectArgs &args) {
    if (m_flags.Test(FLAG_ENABLED)) {
        SpringHitContext context;

        context.m_watcher = m_watcher;
        context.m_charInfo = m_charInfo;
        context.m_params = &m_params;
        context.m_position = &m_position;
        ForEachPlayerOrNpcHit(args, LaunchChar, &context);

        if (context.m_hit && m_model.get() != 0) {
            m_model->RequestMotion(0);
        }
    }
}

void Spring::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_BIND:
        m_flags.Reset(FLAG_ENABLED);
        if (m_object->TestFlags(Target::Status::Enabled)) {
            m_object->ClearFlags(Target::Status::Enabled);
        }
        break;

    case CharCommand::TYPE_RELEASE:
        m_flags.Set(FLAG_ENABLED);
        if (!m_object->TestFlags(Target::Status::Enabled)) {
            m_object->SetFlags(Target::Status::Enabled);
        }
        break;
    }
}

} // namespace Spring

void Spring::Spring::Initialize() {
    RequestResource("SPRING.BIN", REQUEST_BIN);
}

void Spring::Spring::Finalize() {}

void Spring::Spring::Create(SetAdapter *owner) {
    new Spring(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "level", 0, 0, 0, 0.0f, 0.0f, 15.0f, GetParamName, 0},
    {PARAM_SINGLE, "nocontrol time (sec)", 0, 0, 0, 0.0f, 0.0f, 3600.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_springGadgetTypeInfo = {
    "SPRING",
    Spring::Spring::Initialize,
    Spring::Spring::Finalize,
    Spring::Spring::Create,
    0,
    0,
    1,
    1,
    0,
    10,
    s_paramInfo,
};
