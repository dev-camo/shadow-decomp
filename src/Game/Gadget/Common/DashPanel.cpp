/* The DashPanel gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The model's collision callback is a boost::function object built with
 * boost::bind(&DashPanel::OnCollision, this, _1); its manager, invoker and copy functions come
 * from the boost headers. */
#include "Game/Gadget/Common/DashPanel.h"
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

/* What LaunchChar needs to know about the panel (name inferred): the object that remembers the
 * characters already dealt with, the panel's character info and its parameters. LaunchChar sets
 * m_hit when it launches a character; nothing in this file reads it. */
struct DashPanelHitContext {
    DashPanelHitContext() : m_params(0), m_hit(false) {}

    /* 0x00 */ boost::shared_ptr<GadgetUtility::Watcher> m_watcher;
    /* 0x08 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x10 */ const DashPanel::DashPanelParams *m_params;
    /* 0x14 */ bool m_hit;
};
CHECK_SIZEOF(DashPanelHitContext, 0x18);

/* Launch speeds for the levels 0 to 15; a level in between is interpolated (name inferred). */
static const float s_launchSpeeds[16] = {300.0f,  600.0f,  900.0f,  1200.0f, 1500.0f, 1800.0f,
                                         2100.0f, 2400.0f, 2700.0f, 3000.0f, 3300.0f, 3600.0f,
                                         3900.0f, 4200.0f, 4500.0f, 4800.0f};

/* Factors of the push for the levels 0 to 15, interpolated in the same way (name inferred). */
static const float s_pushFactors[16] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
                                        1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f};

/* Launches a player or NPC that touches the panel (name inferred), unless the character has been
 * dealt with: sends it the commands that place it on the panel and launch it along the panel's
 * direction. */
static void LaunchChar(boost::shared_ptr<CharInfo> hit, void *arg) {
    DashPanelHitContext *context = static_cast<DashPanelHitContext *>(arg);
    boost::shared_ptr<GadgetCharInfo> panelInfo = context->m_charInfo.lock();

    if (!panelInfo) {
        return;
    }

    if (context->m_watcher->Check(boost::weak_ptr<CharInfo>(hit))) {
        return;
    }

    hit->ReceiveCommand(new Player::CancelBehaviorCommand(4));
    hit->ReceiveCommand(new ClrVelocityCommand(4));

    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.RotateY(panelInfo->m_rotation.y);
    matrix.RotateX(panelInfo->m_rotation.x);
    matrix.RotateZ(panelInfo->m_rotation.z);

    /* 5 units above the panel along its up direction. */
    Vector3 position = panelInfo->m_position;
    position += matrix.TransformPoint(Vector3(0.0f, 5.0f, 0.0f));
    hit->ReceiveCommand(new SetPositionCommand(position, 4));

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

    Vector3 front = matrix.TransformPoint(Vector3(0.0f, 0.0f, -1.0f));
    Vector3 top = matrix.TransformPoint(Vector3(0.0f, 1.0f, 0.0f));
    Angle3 angles = ForwardUpToRotation(&front, &top, ROTATE_ORDER_ZXY);
    hit->ReceiveCommand(new SetAngleCommand(angles, ROTATE_ORDER_ZXY, 4));

    /* The launch direction points 3 degrees down from the panel's forward direction. */
    Vector3 velocity = Vector3(0.0f, -0.052335955f, -0.9986295f) * speed;
    velocity = matrix.TransformPoint(velocity);
    hit->ReceiveCommand(new SetVelocityCommand(velocity, 4));

    float factor = s_pushFactors[index];

    if (index < 15) {
        float step = s_pushFactors[index + 1];
        step -= factor;
        factor += step * (context->m_params->level - index);
    }

    Vector3 push(0.0f, 0.0f, -1.0f);
    push = matrix.TransformPoint(push);
    push *= factor;
    hit->ReceiveCommand(
        new Player::ActingAccelerateCommand(context->m_params->noControlTime, push));
    hit->ReceiveCommand(new Player::PressGroundCommand(4));

    GadgetUtility::StartVibration(boost::weak_ptr<CharInfo>(hit), 1);

    AudioManager::Instance()->Play(SE_SY16_DASHPANEL, 0, 0);
    context->m_hit = true;
}

namespace DashPanel {

const char *DashPanel::s_name = "DashPanel";

DashPanel::DashPanel(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_DASH_PANEL, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, CommonGadgetFile::DASHPANEL_BIN);
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->m_collisionCallback =
        ColliDetectCallback(boost::bind(&DashPanel::OnCollision, this, _1));
    UpdateModelMatrix();
    m_watcher = GadgetUtility::CreateWatcher();
}

DashPanel::~DashPanel() {
    GadgetUtility::ReleaseWatcher(m_watcher);
}

void DashPanel::UpdateBody(float dt) {
    if (m_watcher) {
        m_watcher->Update(dt);
    }

    if (m_model) {
        m_model->Update(dt);
    }
}

void DashPanel::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model) {
        m_model->UpdateMotion();
        m_model->DrawDebug();

        /* Queues a debug line from the panel along its forward direction (behaviour inferred). */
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

void DashPanel::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
}

void DashPanel::UpdateModelMatrix() {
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

void DashPanel::OnCollision(ColliDetectArgs &args) {
    DashPanelHitContext context;

    context.m_watcher = m_watcher;
    context.m_charInfo = m_charInfo;
    context.m_params = &m_params;
    ForEachPlayerOrNpcHit(args, LaunchChar, &context);
}

} // namespace DashPanel

void DashPanel::DashPanel::Initialize() {
    RequestResourceByIndex(CommonGadgetFile::DASHPANEL_BIN, REQUEST_BIN);
}

void DashPanel::DashPanel::Finalize() {}

void DashPanel::DashPanel::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new DashPanel(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "level", 0, 0, 0, 0.0f, 0.0f, 15.0f, GetParamName, 0},
    {PARAM_SINGLE, "nocontrol time (sec)", 0, 0, 0, 0.0f, 0.0f, 3600.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_dashPanelGadgetTypeInfo = {
    "DASHPANEL",
    DashPanel::DashPanel::Initialize,
    DashPanel::DashPanel::Finalize,
    DashPanel::DashPanel::Create,
    0,
    0,
    3,
    1,
    0,
    10,
    s_paramInfo,
};
