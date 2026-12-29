/* The SpringPanel gadget (behaviour in the class comment). File name inferred from the class.
 * Method names marked "(name inferred)" in the header are not original. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first).
 *
 * The command handler and the model's collision callback are boost::function objects built with
 * boost::bind; their managers, invokers and copy functions come from the boost headers. */
/* Matching workaround: the unit's .data holds the base lists of the type records of TNumEdit's
 * and CharaColliBase's derived classes, which these two headers emit through their stand-in
 * inline functions (see TNumEdit.h). TNumEdit.h comes before CharaColliBaseCharInfo.h, in the
 * order their names appear in the unit's .rodata. Revisit when the original inline functions or
 * their real callers are recovered. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetCallback.h"
#include "Game/SpringPanel.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/CharCommonCommand.h"
#include "Game/PlayerCommand.h"
#include "Game/GameState.h"
#include "Game/GadgetCharCollision.h"
#include "Game/MaterialState.h"
#include "Game/fn_80169BB0.h"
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

/* What LaunchChar needs to know about the panel (name inferred): its character info, its parameters
 * and the position the player is placed at, and, as output, whether one was launched. */
struct SpringPanelHitContext {
    SpringPanelHitContext() : m_params(0), m_position(0), m_hit(false) {}

    /* 0x00 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x08 */ const SpringPanelParams *m_params;
    /* 0x0C */ const Vector3 *m_position;
    /* 0x10 */ bool m_hit;
};
CHECK_SIZEOF(SpringPanelHitContext, 0x14);

/* Launch speeds for the levels 0 to 15; the level in between is interpolated (name inferred). */
static const float s_launchSpeeds[16] = {150.0f,  300.0f,  450.0f,  600.0f,  750.0f,  900.0f,
                                         1050.0f, 1200.0f, 1350.0f, 1500.0f, 1650.0f, 1800.0f,
                                         1950.0f, 2100.0f, 2250.0f, 2400.0f};

/* The three colours that UpdateColor cycles through (names inferred). */
static ColorARGB s_cycleColor0(0xFF, 0x33, 0x00, 0x00);
static ColorARGB s_cycleColor1(0xFF, 0x7F, 0x00, 0x00);
static ColorARGB s_cycleColor2(0xFF, 0x99, 0x33, 0x00);

/* Launches a player that touches the panel (name inferred): unless the panel's character info has
 * expired, sends the player the commands that take its control for a time, place it, turn it and
 * launch it. The integer part of "level" is the index of the speed, which is interpolated towards
 * the next one only below index 15; the level is not range-checked. */
static void LaunchChar(boost::shared_ptr<CharInfo> hit, void *arg) {
    SpringPanelHitContext *context = static_cast<SpringPanelHitContext *>(arg);

    boost::shared_ptr<GadgetCharInfo> panelInfo = context->m_charInfo.lock();

    if (panelInfo.get() == 0) {
        return;
    }

    hit->ReceiveCommand(new Player::IgnoreInputCommand(
        Player::IgnoreInputCommand::KIND_ACCELERATION, context->m_params->noControlTime));
    hit->ReceiveCommand(new ClrVelocityCommand(4));
    hit->ReceiveCommand(new SetPositionCommand(*context->m_position, 4));

    /* The character keeps its x and z rotations and takes the panel's y rotation. */
    Angle3 angles = hit->m_rotation;

    angles.y = panelInfo->m_rotation.y;
    hit->ReceiveCommand(new SetAngleCommand(angles, ROTATE_ORDER_ZXY, 4));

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

    /* The launch direction: the panel's y axis turned by its x and z rotations. */
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.RotateX(panelInfo->m_rotation.x);
    matrix.RotateZ(panelInfo->m_rotation.z);

    Vector3 direction(0.0f, 1.0f, 0.0f);

    direction = matrix * direction;
    direction *= speed;

    hit->ReceiveCommand(new SetVelocityCommand(direction, 4));
    hit->ReceiveCommand(new Player::LaunchCommand(0, 4));

    /* Passes SE_Z2056_PANEL_SPRING and the position the character was placed at to
     * AudioManager::Play, and kind 5 to fn_8034DF48, discarding its result (behaviour inferred). */
    AudioManager::Instance()->Play(SE_Z2056_PANEL_SPRING, context->m_position, 0,
                                   SE_OPTION_POSITION);
    fn_8034DF48(5, -2);
    context->m_hit = true;
}

const char *SpringPanel::s_name = "SpringPanel";

SpringPanel::SpringPanel(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_params, sizeof(m_params));

    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_SPRING, CharInfo::CATEGORY_GADGET, "SpringPanel");
    m_charInfo->m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit);
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&SpringPanel::OnCommand, this, _1));

    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "SPRINGPANEL.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableMaterialSetting("mat");
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->m_collisionCallback =
        ColliDetectCallback(boost::bind(&SpringPanel::OnCollision, this, _1));

    m_position.Clear();
    m_object = Target::Create(Target::Status::Homing);

    ReadOwner(m_owner);
    UpdateModelMatrix();
}

SpringPanel::~SpringPanel() {
    Target::Release(m_object);

    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }
}

void SpringPanel::UpdateBody(float dt) {
    if (m_model != 0) {
        m_model->Update(dt);
    }

    UpdateModelMatrix();
    UpdateColor();
}

void SpringPanel::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model != 0) {
        m_model->UpdateMotion();
        m_model->DrawDebug();

        /* Queues a debug line from (0, 10, 0) to (0, 1000000, 0) in the panel's frame: its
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

void SpringPanel::UpdateDebug(float) {
    UpdateColor();
}

void SpringPanel::UpdateColor() {
    MaterialState *material = m_model->GetMaterialState("mat");
    float time = g_gameState.clock.stageTime;
    float t = time - (int)time;

    if (t < 0.5f) {
        InterpolateMaterialColor(material, t, 0.0f, 0.5f, s_cycleColor0, s_cycleColor1);
    } else if (t < 0.8333333f) {
        InterpolateMaterialColor(material, t, 0.5f, 0.8333333f, s_cycleColor1, s_cycleColor2);
    } else if (t < 1.0f) {
        InterpolateMaterialColor(material, t, 0.8333333f, 1.0f, s_cycleColor2, s_cycleColor0);
    }
}

void SpringPanel::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
}

void SpringPanel::UpdateModelMatrix() {
    if (m_model != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        m_model->SetMatrix(&matrix);

        Vector3 top(0.0f, 20.0f, 0.0f);

        m_position = matrix * top;

        if (m_object.get() != 0) {
            m_object->SetPosition(m_position);
        }
    }
}

void SpringPanel::OnCollision(ColliDetectArgs &args) {
    SpringPanelHitContext context;

    context.m_charInfo = m_charInfo;
    context.m_params = &m_params;
    context.m_position = &m_position;
    ForEachPlayerHit(args, LaunchChar, &context);

    if (context.m_hit && m_model != 0) {
        m_model->DisableCollisionCallbacks(1.0f);
    }
}

void SpringPanel::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_BIND:
        if (m_object->TestFlags(Target::Status::Enabled)) {
            m_object->ClearFlags(Target::Status::Enabled);
        }
        break;

    case CharCommand::TYPE_RELEASE:
        if (!m_object->TestFlags(Target::Status::Enabled)) {
            m_object->SetFlags(Target::Status::Enabled);
        }
        break;
    }
}

void SpringPanel::Initialize() {
    RequestResource("SPRINGPANEL.BIN", REQUEST_BIN);
}

void SpringPanel::Finalize() {}

void SpringPanel::Create(SetAdapter *owner) {
    new SpringPanel(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "level", 0, 0, 0, 0.0f, 0.0f, 15.0f, GetParamName, 0},
    {PARAM_SINGLE, "nocontrol time (sec)", 0, 0, 0, 0.0f, 0.0f, 3600.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_springPanelGadgetTypeInfo = {
    "ELEC_SPRING",
    SpringPanel::Initialize,
    SpringPanel::Finalize,
    SpringPanel::Create,
    0,
    0,
    0x7DE,
    1,
    0,
    10,
    s_paramInfo,
};
