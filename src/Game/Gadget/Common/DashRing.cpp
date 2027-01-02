/* The DashRing gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The model's collision callback is a boost::function object built with
 * boost::bind(&DashRing::OnCollision, this, _1); its manager, invoker and copy functions come
 * from the boost headers. */
#include "Game/Gadget/Common/DashRing.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/Common/CommonGadgetFile.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetCallback.h"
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
#include "boost/weak_ptr.hpp"

using Sonicteam::System::Geometry::Line;

/* What LaunchChar needs to know about the ring (name inferred): the object that remembers the
 * characters already dealt with, the ring's character info and its parameters. LaunchChar sets
 * m_hit when it launches a character; nothing in this file reads it. */
struct DashRingHitContext {
    DashRingHitContext() : m_params(0), m_hit(false) {}

    /* 0x00 */ boost::shared_ptr<GadgetUtility::Watcher> m_watcher;
    /* 0x08 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x10 */ const DashRing::DashRingParams *m_params;
    /* 0x14 */ bool m_hit;
};
CHECK_SIZEOF(DashRingHitContext, 0x18);

/* Launch speeds for the levels 0 to 15; a level in between is interpolated (name inferred). */
static const float s_launchSpeeds[16] = {400.0f,  600.0f,  800.0f,  1000.0f, 1200.0f, 1400.0f,
                                         1600.0f, 1800.0f, 2000.0f, 2200.0f, 2400.0f, 2600.0f,
                                         2800.0f, 3000.0f, 3200.0f, 3400.0f};

/* Launches a player or NPC that touches the ring (name inferred), unless the character has been
 * dealt with: sends it the commands that take its control for a time, place it at the ring and
 * launch it along the ring's direction. */
static void LaunchChar(boost::shared_ptr<CharInfo> hit, void *arg) {
    DashRingHitContext *context = static_cast<DashRingHitContext *>(arg);
    boost::shared_ptr<GadgetCharInfo> ringInfo = context->m_charInfo.lock();

    if (!ringInfo) {
        return;
    }

    if (context->m_watcher->Check(boost::weak_ptr<CharInfo>(hit))) {
        return;
    }

    hit->ReceiveCommand(new Player::IgnoreInputCommand(Player::IgnoreInputCommand::KIND_INPUT,
                                                       context->m_params->noControlTime));
    hit->ReceiveCommand(new ClrVelocityCommand(4));
    hit->ReceiveCommand(new SetPositionCommand(ringInfo->m_position, 4));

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
    matrix.RotateY(ringInfo->m_rotation.y);
    matrix.RotateX(ringInfo->m_rotation.x);
    matrix.RotateZ(ringInfo->m_rotation.z);

    Vector3 velocity(0.0f, 0.0f, -1.0f);
    velocity = matrix.TransformPoint(velocity);
    velocity *= speed;

    Vector3 up(0.0f, 1.0f, 0.0f);
    Angle3 angles = ForwardUpToRotation(&velocity, &up, ROTATE_ORDER_ZXY);

    hit->ReceiveCommand(new SetAngleCommand(angles, ROTATE_ORDER_ZXY, 4));
    hit->ReceiveCommand(new SetVelocityCommand(velocity, 4));
    hit->ReceiveCommand(new Player::LaunchCommand(0, 4));

    GadgetUtility::StartVibration(boost::weak_ptr<CharInfo>(hit), 1);

    AudioManager::Instance()->Play(SE_SY18_DASHRING2, 0, 0);
    context->m_hit = true;
}

namespace DashRing {

const char *DashRing::s_name = "DashRing";

DashRing::DashRing(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    /* The parameters are read here, before the character info and the model exist, and again by
     * ReadOwner below together with the position and rotation (the reason is not known). */
    owner->GetParams(&m_params, sizeof(m_params));
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_DASH_RING, CharInfo::CATEGORY_GADGET);
    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, CommonGadgetFile::DASHRING_BIN);
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->m_collisionCallback =
        ColliDetectCallback(boost::bind(&DashRing::OnCollision, this, _1));
    ReadOwner(m_owner);
    UpdateModelMatrix();
    m_sound = PlayLoopFollowing(SE_SY17_DASHRING1, &m_charInfo->m_position, this);
    m_watcher = GadgetUtility::CreateWatcher();
}

DashRing::~DashRing() {
    GadgetUtility::ReleaseWatcher(m_watcher);
    m_sound.Stop();
}

void DashRing::UpdateBody(float dt) {
    if (m_watcher) {
        m_watcher->Update(dt);
    }

    if (m_model) {
        m_model->Update(dt);
    }
}

void DashRing::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model) {
        m_model->UpdateMotion();
        m_model->DrawDebug();

        /* Queues a debug line from the ring along its forward direction (behaviour inferred). */
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);

        Vector3 start(0.0f, 0.0f, 0.0f);
        Vector3 end(0.0f, 0.0f, -1000000.0f);

        start = matrix.TransformPoint(start);
        end = matrix.TransformPoint(end);
        DrawDebugLine(Line(start, end), g_defaultDebugColor);
    }
}

void DashRing::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
}

void DashRing::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        m_model->SetMatrix(&matrix);
    }
}

void DashRing::OnCollision(ColliDetectArgs &args) {
    DashRingHitContext context;

    context.m_watcher = m_watcher;
    context.m_charInfo = m_charInfo;
    context.m_params = &m_params;
    ForEachPlayerOrNpcHit(args, LaunchChar, &context);
}

} // namespace DashRing

void DashRing::DashRing::Initialize() {
    RequestResourceByIndex(CommonGadgetFile::DASHRING_BIN, REQUEST_BIN);
}

void DashRing::DashRing::Finalize() {}

void DashRing::DashRing::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new DashRing(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "level", 0, 0, 0, 0.0f, 0.0f, 15.0f, GetParamName, 0},
    {PARAM_SINGLE, "nocontrol time (sec)", 0, 0, 0, 0.0f, 0.0f, 3600.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_dashRingGadgetTypeInfo = {
    "DASHRING",
    DashRing::DashRing::Initialize,
    DashRing::DashRing::Finalize,
    DashRing::DashRing::Create,
    0,
    0,
    6,
    1,
    0,
    10,
    s_paramInfo,
};
