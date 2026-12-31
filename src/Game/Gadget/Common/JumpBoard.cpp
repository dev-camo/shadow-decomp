/* The JumpBoard gadget (behaviour in the class comment). File name inferred from the class.
 * Method names marked "(name inferred)" in the header are not original. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first).
 *
 * The model's collision callback is a boost::function object built with
 * boost::bind(&JumpBoard::OnCollision, this, _1); its manager, invoker and copy functions come from
 * the boost headers. */
#include "Game/Gadget/Common/JumpBoard.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/Common/CommonGadgetFile.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetCallback.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Math/SharedConstants.h"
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

/* What LaunchChar needs to know about the board (name inferred): the object that remembers the
 * characters already dealt with, the board's character info and its parameters, and, as output,
 * whether anybody was launched (JumpBoard's OnCollision does not read it). */
struct JumpBoardHitContext {
    JumpBoardHitContext() : m_params(0), m_hit(false) {}

    /* 0x00 */ boost::shared_ptr<GadgetUtility::Watcher> m_watcher;
    /* 0x08 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x10 */ const JumpBoardParams *m_params;
    /* 0x14 */ bool m_hit;
};
CHECK_SIZEOF(JumpBoardHitContext, 0x18);

/* Launch speeds for the levels 0 to 15; the level in between is interpolated (name inferred). */
static const float s_launchSpeeds[16] = {600.0f,  900.0f,  1200.0f, 1500.0f, 1800.0f, 2100.0f,
                                         2400.0f, 2700.0f, 3000.0f, 3300.0f, 3600.0f, 3900.0f,
                                         4200.0f, 4500.0f, 4800.0f, 5100.0f};

/* Scales of the direction passed to Player::ActingAccelerateCommand for the levels 0 to 15,
 * interpolated like the speeds (name inferred). */
static const float s_accelerationScales[16] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
                                               1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f};

/* Launches a player or NPC that touches the board (name inferred), unless the character has been
 * dealt with: sends it the commands that place it above the board and launch it. */
static void LaunchChar(boost::shared_ptr<CharInfo> hit, void *arg) {
    JumpBoardHitContext *context = static_cast<JumpBoardHitContext *>(arg);
    boost::shared_ptr<GadgetCharInfo> boardInfo = context->m_charInfo.lock();

    if (!boardInfo) {
        return;
    }

    if (context->m_watcher->Check(boost::weak_ptr<CharInfo>(hit))) {
        return;
    }

    hit->ReceiveCommand(new ClrVelocityCommand(4));

    Vector3 position = boardInfo->m_position;
    position.y += 5.0f;
    hit->ReceiveCommand(new SetPositionCommand(position, 4));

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

    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.RotateY(boardInfo->m_rotation.y);
    matrix.RotateX(boardInfo->m_rotation.x);
    matrix.RotateZ(boardInfo->m_rotation.z);
    matrix.RotateX(context->m_params->angle * (g_pi / 180.0f));

    Vector3 direction(0.0f, 0.0f, -1.0f);
    direction = matrix.TransformPoint(direction);
    direction *= speed;

    hit->ReceiveCommand(new SetVelocityCommand(direction, 4));
    hit->ReceiveCommand(new Player::LaunchCommand(0, 4));

    float scale = s_accelerationScales[index];

    if (index < 15) {
        float step = s_accelerationScales[index + 1];
        step -= scale;
        scale += step * (context->m_params->level - index);
    }

    Vector3 acceleration(0.0f, 0.0f, -1.0f);
    acceleration = matrix.TransformPoint(acceleration);
    acceleration *= scale;

    hit->ReceiveCommand(
        new Player::ActingAccelerateCommand(context->m_params->noControlTime, acceleration));

    GadgetUtility::StartVibration(boost::weak_ptr<CharInfo>(hit), 1);

    AudioManager::Instance()->Play(SE_SY16_DASHPANEL, 0, 0);
    context->m_hit = true;
}

namespace JumpBoard {

const char *JumpBoard::s_name = "JumpBoard";

JumpBoard::JumpBoard(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_params, sizeof(m_params));
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_JUMP_BOARD, CharInfo::CATEGORY_GADGET);
    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, CommonGadgetFile::JUMPBOARD_BIN);
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->m_collisionCallback =
        ColliDetectCallback(boost::bind(&JumpBoard::OnCollision, this, _1));
    ReadOwner(m_owner);
    UpdateModelMatrix();
    m_watcher = GadgetUtility::CreateWatcher();
}

JumpBoard::~JumpBoard() {
    GadgetUtility::ReleaseWatcher(m_watcher);
}

void JumpBoard::UpdateBody(float dt) {
    if (m_watcher) {
        m_watcher->Update(dt);
    }

    if (m_model) {
        m_model->Update(dt);
    }
}

void JumpBoard::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model) {
        m_model->UpdateMotion();
        m_model->DrawDebug();

        /* Queues a debug line along the launch direction, starting at the point 5 up from the
         * board's origin in the board's frame turned by the angle (behaviour inferred). */
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);

        Vector3 start(0.0f, 5.0f, 0.0f);
        Vector3 end(0.0f, 5.0f, -1000000.0f);

        matrix.RotateX(m_params.angle * (g_pi / 180.0f));
        start = matrix.TransformPoint(start);
        end = matrix.TransformPoint(end);
        DrawDebugLine(Line(start, end), g_defaultDebugColor);
    }
}

void JumpBoard::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
}

void JumpBoard::UpdateModelMatrix() {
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

void JumpBoard::OnCollision(ColliDetectArgs &args) {
    JumpBoardHitContext context;

    context.m_watcher = m_watcher;
    context.m_charInfo = m_charInfo;
    context.m_params = &m_params;
    ForEachPlayerOrNpcHit(args, LaunchChar, &context);
}

} // namespace JumpBoard

void JumpBoard::JumpBoard::Initialize() {
    RequestResourceByIndex(CommonGadgetFile::JUMPBOARD_BIN, REQUEST_BIN);
}

void JumpBoard::JumpBoard::Finalize() {}

void JumpBoard::JumpBoard::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new JumpBoard(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "level", 0, 0, 0, 0.0f, 0.0f, 15.0f, GetParamName, 0},
    {PARAM_SINGLE, "angle", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "nocontrol time (sec)", 0, 0, 0, 0.0f, 0.0f, 3600.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_jumpBoardGadgetTypeInfo = {"JUMP_BOARD",
                                            JumpBoard::JumpBoard::Initialize,
                                            JumpBoard::JumpBoard::Finalize,
                                            JumpBoard::JumpBoard::Create,
                                            0,
                                            0,
                                            4,
                                            1,
                                            0,
                                            10,
                                            s_paramInfo};
