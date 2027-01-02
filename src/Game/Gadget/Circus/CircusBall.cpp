/* CircusBall::CircusBall (class name from RTTI; the gadget's descriptor is "CIRCUS_BALL"): a ball
 * of the circus stage that, when a character touches it, takes the character's control for a time
 * and launches it along a direction given by the gadget's angle with a speed that the gadget's
 * level selects (behaviour inferred). The parameter "type" tells whether the ball starts on its own
 * (normal) or waits for the switch of its com id (key). File name inferred from the class. Method
 * names marked "(name inferred)" are not original. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCallback.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Common/Target.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Gadget/GadgetBuilder.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using Sonicteam::System::Geometry::Line;

/* The gadget parameters in the order of the descriptor's table below. */
struct CircusBallParams {
    /* The values of type, named after the table's labels "type : normal" and "type : key". */
    enum Type { TYPE_NORMAL = 0, TYPE_KEY = 1 };

    CircusBallParams() : type(TYPE_NORMAL), level(0.0f), noControlTime(0.0f), angle(0.0f) {}

    /* 0x0 */ s32 type;            /* Type */
    /* 0x4 */ float level;         /* selects the launch speed */
    /* 0x8 */ float noControlTime; /* seconds the character cannot be controlled */
    /* 0xC */ float angle;         /* degrees */
};
CHECK_SIZEOF(CircusBallParams, 0x10);

/* What LaunchChar needs to know about the ball (name inferred): the handle that remembers the
 * characters already dealt with, the ball's character info, its parameters and its position, and,
 * as output, whether anybody was launched. */
struct CircusBallHitContext {
    CircusBallHitContext() : m_params(0), m_position(0), m_hit(false) {}

    /* 0x00 */ boost::shared_ptr<GadgetUtility::Watcher> m_watcher;
    /* 0x08 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x10 */ const CircusBallParams *m_params;
    /* 0x14 */ const Vector3 *m_position;
    /* 0x18 */ bool m_hit;
};
CHECK_SIZEOF(CircusBallHitContext, 0x1C);

/* Launch speeds for the levels 0 to 15; the level in between is interpolated (name inferred). */
static const float s_launchSpeeds[16] = {150.0f,  300.0f,  450.0f,  600.0f,  750.0f,  900.0f,
                                         1050.0f, 1200.0f, 1350.0f, 1500.0f, 1650.0f, 1800.0f,
                                         1950.0f, 2100.0f, 2250.0f, 2400.0f};

/* Launches a player or NPC that touches the ball (name inferred), unless the character has been
 * dealt with: sends it the commands that take its control for a time, place it at the ball's
 * position and launch it. */
static void LaunchChar(boost::shared_ptr<CharInfo> hit, void *arg) {
    CircusBallHitContext *context = static_cast<CircusBallHitContext *>(arg);

    boost::shared_ptr<GadgetCharInfo> ballInfo = context->m_charInfo.lock();

    if (!ballInfo) {
        return;
    }

    if (context->m_watcher->Check(boost::weak_ptr<CharInfo>(hit))) {
        return;
    }

    hit->ReceiveCommand(new Player::IgnoreInputCommand(Player::IgnoreInputCommand::KIND_INPUT,
                                                       context->m_params->noControlTime));
    hit->ReceiveCommand(new ClrVelocityCommand(4));
    hit->ReceiveCommand(new SetPositionCommand(*context->m_position, 4));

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
    matrix.RotateY(ballInfo->m_rotation.y);
    matrix.RotateX(-context->m_params->angle * (g_pi / 180.0f));

    Vector3 direction(0.0f, 1.0f, 0.0f);

    direction = matrix.TransformPoint(direction);
    direction *= speed;

    hit->ReceiveCommand(new SetVelocityCommand(direction, 4));
    hit->ReceiveCommand(new Player::LaunchCommand(0, 4));

    GadgetUtility::StartVibration(boost::weak_ptr<CharInfo>(hit), 5);

    AudioManager::Instance()->Play(SE_Z4046_BOUNCING, 0, 0);
    context->m_hit = true;
}

namespace CircusBall {

class CircusBall : public Gadget {
  public:
    /* The values of m_state (names inferred). Nothing stores STATE_UNUSED_3. */
    enum State {
        STATE_START = 0,   /* after construction or a reset, until the next update */
        STATE_WAITING = 1, /* hidden, until the switch is on */
        STATE_ACTIVE = 2,
        STATE_UNUSED_3 = 3
    };

    /* The numbers of the motions of PR0302CIRCUSBALL.MTP and PR0300HORRORBALL.MTP (names inferred
     * from where they are played; in the files they end in "_scale1" and "_scale2"). */
    enum Motion { MOTION_APPEAR = 1, MOTION_LAUNCH = 2 };

    CircusBall(Task *parent, SetAdapter *owner);
    virtual ~CircusBall();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests CIRCUSBALL.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads position, rotation, parameters and com id from the owner (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info and the target at the model's origin (name
     * inferred). */
    void UpdateModelMatrix();
    /* Attaches the character info to the model's "ball" node, installs the collision callback and
     * creates the target (name inferred). */
    void StartCollision();
    /* The model's collision callback (name inferred). */
    void OnCollision(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetUtility::Watcher> m_watcher;
    /* 0x48 */ boost::shared_ptr<Target> m_target;
    /* 0x50 */ GadgetBuilder::GadgetData *m_gadgetData;
    /* 0x54 */ CircusBallParams m_params;
    /* 0x64 */ Vector3 m_position;
    /* 0x70 */ State m_state;
    /* 0x74 */ s32 m_comId; /* the owner's com id (SetAdapter::GetComId) */
};
CHECK_SIZEOF_GC(CircusBall, 0x78);
CHECK_SIZEOF_PS2(CircusBall, 0x90);

const char *CircusBall::s_name = "CircusBall";

CircusBall::CircusBall(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_CIRCUS_BALL, CharInfo::CATEGORY_GADGET, "CircusBall");
    ReadOwner(m_owner);
    m_gadgetData = static_cast<GadgetBuilder::GadgetData *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "CIRCUSBALL.BIN"));
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "CIRCUSBALL.BIN");
    m_model->CreateModel(0, 0);
    m_model->SetupMotion(0);
    m_model->EnableMotionYMove();
    m_position.Clear();
    UpdateModelMatrix();
    m_watcher = GadgetUtility::CreateWatcher();
}

CircusBall::~CircusBall() {
    GadgetUtility::ReleaseWatcher(m_watcher);
    Target::Release(m_target);
}

void CircusBall::StartCollision() {
    m_model->EnableCollisionSetting("ball", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->m_collisionCallback =
        ColliDetectCallback(boost::bind(&CircusBall::OnCollision, this, _1));
    m_target = Target::Create(Target::Status::Homing);
}

void CircusBall::UpdateBody(float dt) {
    if (m_watcher) {
        m_watcher->Update(dt);
    }

    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        /* A normal ball is active at once, a key ball waits for its switch. */
        if (m_params.type == CircusBallParams::TYPE_NORMAL) {
            m_state = STATE_ACTIVE;
            StartCollision();
        } else {
            m_state = STATE_WAITING;
            m_model->Hide();
        }
        break;

    case STATE_WAITING:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_model->Show();
            m_model->RequestMotion(0, MOTION_APPEAR);
            m_state = STATE_ACTIVE;
            StartCollision();

            GadgetBuilder::SoundInfo *soundInfo =
                GadgetBuilder::FindSoundInfo(m_gadgetData, m_model->GetModelName());

            if (soundInfo) {
                AudioManager::Instance()->Play(soundInfo->soundId, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }
        }
        break;

    case STATE_ACTIVE:
    case STATE_UNUSED_3:
        break;
    }

    UpdateModelMatrix();
}

void CircusBall::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model) {
        m_model->UpdateMotion();
        m_model->DrawDebug();

        /* Queues a debug line from the ball along its launch direction (behaviour inferred). */
        Vector3 start(0.0f, 0.0f, 0.0f);
        Vector3 end(0.0f, 1000000.0f, 0.0f);
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(-m_params.angle * (g_pi / 180.0f));
        start = matrix.TransformPoint(start);
        end = matrix.TransformPoint(end);
        DrawDebugLine(Line(start, end), g_defaultDebugColor);
    }
}

void CircusBall::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
    m_state = STATE_START;
}

void CircusBall::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);

        Vector3 origin(0.0f, 0.0f, 0.0f);

        m_position = matrix.TransformPoint(origin);

        if (m_target) {
            m_target->SetPosition(m_position);
        }
    }
}

void CircusBall::OnCollision(ColliDetectArgs &args) {
    CircusBallHitContext context;

    context.m_watcher = m_watcher;
    context.m_charInfo = m_charInfo;
    context.m_params = &m_params;
    context.m_position = &m_position;
    ForEachPlayerOrNpcHit(args, LaunchChar, &context);

    if (context.m_hit && m_model) {
        m_model->RequestMotion(0, MOTION_LAUNCH);
    }
}

} // namespace CircusBall

void CircusBall::CircusBall::Initialize() {
    RequestResource("CIRCUSBALL.BIN", REQUEST_BIN);
}

void CircusBall::CircusBall::Finalize() {}

void CircusBall::CircusBall::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new CircusBall(parent, owner);
}

/* The names of the values of the "type" parameter. */
static const char *s_typeLabels[2] = {"type : normal", "type : key"};

/* The label callback of the descriptor's first parameter (name inferred). */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    if (cursor->m_index == 0) {
        return s_typeLabels[cursor->m_value];
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "type", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "level", 0, 0, 0, 0.0f, 0.0f, 15.0f, GetParamName, 0},
    {PARAM_SINGLE, "nocontrol time (sec)", 0, 0, 0, 0.0f, 0.0f, 3600.0f, GetParamName, 0},
    {PARAM_SINGLE, "angle", 0, 0, 0, 0.0f, 0.0f, 360.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_circusBallGadgetTypeInfo = {
    "CIRCUS_BALL",
    CircusBall::CircusBall::Initialize,
    CircusBall::CircusBall::Finalize,
    CircusBall::CircusBall::Create,
    0,
    0,
    0xC80,
    1,
    0,
    10,
    s_paramInfo,
};
