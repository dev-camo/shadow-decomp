/* The LongSpring gadget (behaviour in the class comment). File name inferred from the class.
 * Method names marked "(name inferred)" in the header are not original. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first).
 *
 * The model's collision callback is a boost::function object built with
 * boost::bind(&LongSpring::OnCollision, this, _1); its manager, invoker and copy functions come
 * from the boost headers. */
#include "Game/Gadget/Common/LongSpring.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/Common/CommonGadgetFile.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetCallback.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerBehaviorLaunch.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using Sonicteam::System::Geometry::Line;

/* What LaunchChar needs to know about the spring (name inferred): the object that remembers the
 * characters already dealt with, the spring's character info, its parameters and its three launch
 * points, and, as output, whether anybody was launched. */
struct LongSpringHitContext {
    LongSpringHitContext() : m_params(0), m_launchPoints(0), m_hit(false) {}

    /* 0x00 */ boost::shared_ptr<GadgetUtility::Watcher> m_watcher;
    /* 0x08 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x10 */ const LongSpringParams *m_params;
    /* 0x14 */ const Vector3 *m_launchPoints;
    /* 0x18 */ bool m_hit;
};
CHECK_SIZEOF(LongSpringHitContext, 0x1C);

/* Launch speeds for the levels 0 to 15; the level in between is interpolated (name inferred). */
static const float s_launchSpeeds[16] = {150.0f,  300.0f,  450.0f,  600.0f,  750.0f,  900.0f,
                                         1050.0f, 1200.0f, 1350.0f, 1500.0f, 1650.0f, 1800.0f,
                                         1950.0f, 2100.0f, 2250.0f, 2400.0f};

/* Launches a player or NPC that touches the spring (name inferred), unless the character has been
 * dealt with: sends it the commands that place it at the nearest launch point and launch it. */
static void LaunchChar(boost::shared_ptr<CharInfo> hit, void *arg) {
    LongSpringHitContext *context = static_cast<LongSpringHitContext *>(arg);
    boost::shared_ptr<GadgetCharInfo> springInfo = context->m_charInfo.lock();

    if (!springInfo) {
        return;
    }

    if (context->m_watcher->Check(boost::weak_ptr<CharInfo>(hit))) {
        return;
    }

    hit->ReceiveCommand(new SpringCommand());
    hit->ReceiveCommand(new Player::IgnoreInputCommand(
        Player::IgnoreInputCommand::KIND_ACCELERATION, context->m_params->noControlTime));
    hit->ReceiveCommand(new ClrVelocityCommand(4));

    float nearestDistanceSquared = 100000000.0f;
    int nearest = 0;

    for (int i = 0; i < 3; i++) {
        float distanceSquared = (hit->m_position - context->m_launchPoints[i]).LengthSquared();

        if (distanceSquared < nearestDistanceSquared) {
            nearestDistanceSquared = distanceSquared;
            nearest = i;
        }
    }

    int index = (int)context->m_params->level;
    float speed = s_launchSpeeds[index];

    if (index < 15) {
        /* The step to the next entry is formed in a variable of its own in two statements
         * (spelling inferred): the original keeps the entry and the step in one register while
         * the index is converted, and reuses one stack slot for its conversions, which the step
         * written inside the last expression does not give. */
        float step = s_launchSpeeds[index + 1];
        step -= speed;
        speed += step * (context->m_params->level - index);
    }

    hit->ReceiveCommand(new SetPositionCommand(context->m_launchPoints[nearest], 4));

    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.RotateY(springInfo->m_rotation.y);
    matrix.RotateX(springInfo->m_rotation.x);
    matrix.RotateZ(springInfo->m_rotation.z);

    Vector3 direction(0.0f, 1.0f, 0.0f);
    direction = matrix.TransformPoint(direction);
    direction *= speed;

    hit->ReceiveCommand(new SetVelocityCommand(direction, 4));
    hit->ReceiveCommand(
        new Player::LaunchCommand(Player::Behavior::InitializeArgsLaunch::FLAG_ATTACK, 4));

    GadgetUtility::StartVibration(boost::weak_ptr<CharInfo>(hit), 5);

    AudioManager::Instance()->Play(SE_SY15_SPRING, 0, 0);
    context->m_hit = true;
}

namespace LongSpring {

const char *LongSpring::s_name = "LongSpring";

LongSpring::LongSpring(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_params, sizeof(m_params));
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_SPRING, CharInfo::CATEGORY_GADGET, "LongSpring");
    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, CommonGadgetFile::LONGSPRING_BIN);
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->m_collisionCallback =
        ColliDetectCallback(boost::bind(&LongSpring::OnCollision, this, _1));
    m_model->SetupMotion("motion");
    m_model->EnableMotionYMove();

    for (int i = 0; i < 3; i++) {
        m_launchPoints[i].Clear();
        m_targets[i] = Target::Create(Target::Status::Homing);
    }

    ReadOwner(m_owner);
    UpdateModelMatrix();
    m_watcher = GadgetUtility::CreateWatcher();
}

LongSpring::~LongSpring() {
    GadgetUtility::ReleaseWatcher(m_watcher);

    for (int i = 0; i < 3; i++) {
        Target::Release(m_targets[i]);
    }
}

void LongSpring::UpdateBody(float dt) {
    if (m_watcher) {
        m_watcher->Update(dt);
    }

    if (m_model) {
        m_model->Update(dt);
    }

    UpdateModelMatrix();
}

void LongSpring::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model) {
        m_model->UpdateMotion();
        m_model->DrawDebug();

        /* Queues a debug line upwards from each launch point (behaviour inferred). */
        static const Vector3 s_lineStarts[3] = {Vector3(0.0f, 10.0f, 10.0f),
                                                Vector3(20.0f, 10.0f, 10.0f),
                                                Vector3(-20.0f, 10.0f, 10.0f)};
        static const Vector3 s_lineEnds[3] = {Vector3(0.0f, 1000000.0f, 10.0f),
                                              Vector3(20.0f, 1000000.0f, 10.0f),
                                              Vector3(-20.0f, 1000000.0f, 10.0f)};
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);

        for (int i = 0; i < 3; i++) {
            Vector3 start;
            Vector3 end;

            start = matrix.TransformPoint(s_lineStarts[i]);
            end = matrix.TransformPoint(s_lineEnds[i]);
            DrawDebugLine(Line(start, end), g_defaultDebugColor);
        }
    }
}

void LongSpring::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
}

void LongSpring::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        m_model->SetMatrix(&matrix);

        /* The launch points' offsets in the model's frame. */
        static Vector3 s_launchPointOffsets[3] = {Vector3(0.0f, 10.0f, 10.0f),
                                                  Vector3(20.0f, 10.0f, 10.0f),
                                                  Vector3(-20.0f, 10.0f, 10.0f)};

        for (int i = 0; i < 3; i++) {
            m_launchPoints[i] = matrix.TransformPoint(s_launchPointOffsets[i]);

            if (m_targets[i]) {
                m_targets[i]->SetPosition(m_launchPoints[i]);
            }
        }
    }
}

void LongSpring::OnCollision(ColliDetectArgs &args) {
    LongSpringHitContext context;

    context.m_watcher = m_watcher;
    context.m_charInfo = m_charInfo;
    context.m_params = &m_params;
    context.m_launchPoints = m_launchPoints;
    ForEachPlayerOrNpcHit(args, LaunchChar, &context);

    if (context.m_hit && m_model) {
        m_model->RequestMotion(0);
    }
}

} // namespace LongSpring

void LongSpring::LongSpring::Initialize() {
    RequestResourceByIndex(CommonGadgetFile::LONGSPRING_BIN, REQUEST_BIN);
}

void LongSpring::LongSpring::Finalize() {}

void LongSpring::LongSpring::Create(SetAdapter *owner) {
    new LongSpring(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "level", 0, 0, 0, 0.0f, 0.0f, 15.0f, GetParamName, 0},
    {PARAM_SINGLE, "nocontrol time (sec)", 0, 0, 0, 0.0f, 0.0f, 3600.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_longSpringGadgetTypeInfo = {"LONGSPRING",
                                             LongSpring::LongSpring::Initialize,
                                             LongSpring::LongSpring::Finalize,
                                             LongSpring::LongSpring::Create,
                                             0,
                                             0,
                                             2,
                                             1,
                                             0,
                                             10,
                                             s_paramInfo};
