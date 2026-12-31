/* Fan::Fan (class name from RTTI; the gadget's descriptors are "FAN" and "FAN STAGE", which differ
 * in the first argument the constructor passes to CreateGadgetModelInfo with FAN.BIN): a fan with a
 * collision cylinder or box. While the fan runs, every character info its collision object touches
 * is sent an AccelerateCommand along the fan's axis scaled by the parameter "power" (for an upward
 * fan, less the higher it is above the fan; none once the fan's own character info has expired),
 * and, when IsPlayerInStream is false for the character info nearest to the fan, every character
 * info its collision object touches that has ID_PLAYER is sent a ClrVelocityCommand and a
 * Player::StreamCommand (m_target keeps the last one) that UpdateBody ends again. Each command is a
 * request: the pointer passed is null when its allocation fails (behaviour inferred). File name
 * inferred from the namespace. Method names marked "(name inferred)" are not original. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The collision callback is a boost::function object built with boost::bind(&Fan::OnCollision,
 * this, _1); its manager, invoker and copy functions come from the boost headers. */
#include <cmath>
#include "Game/Gadget/Common/Fan.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Gadget/GadgetCallback.h"
#include "Game/Gadget/GadgetCommand.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Math/SharedConstants.h"
#include "Game/GameState/GameState.h"
#include "Game/Gadget/SwitchManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::CharaColliBase;

namespace Fan {

static const char *s_modelFileName = "FAN.BIN";
const char *Fan::s_name = "Fan";

/* What StartStream and BlowChar need (name inferred). */
struct HitContext {
    HitContext() : m_params(0), m_hit(false) {}

    /* 0x00 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x08 */ boost::weak_ptr<CharInfo> m_target; /* the last player sent a command */
    /* 0x10 */ FanParams *m_params;
    /* 0x14 */ bool m_hit; /* set when the callback sent a command */
};
CHECK_SIZEOF(HitContext, 0x18);

/* Blows a player along the fan's axis (name inferred), unless the fan's character info has expired:
 * sends it an AccelerateCommand along the axis scaled by the parameter "power", for an upward fan
 * also by (top - height) / top, where height is the player's height above the fan (at least 0) and
 * top is twice "Z" plus 5 times the cosine of g_gameState.clock.totalTime. Then sets m_hit and
 * m_target. */
static void BlowChar(boost::shared_ptr<CharInfo> hit, void *arg) {
    HitContext *context = static_cast<HitContext *>(arg);
    boost::shared_ptr<GadgetCharInfo> charInfo(context->m_charInfo.lock());

    if (!charInfo) {
        return;
    }

    Vector3 acceleration(0.0f, 1.0f, 0.0f);
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.RotateY(charInfo->m_rotation.y);
    matrix.RotateX(charInfo->m_rotation.x);
    matrix.RotateZ(charInfo->m_rotation.z);
    acceleration = matrix * acceleration;
    acceleration *= context->m_params->power;

    if (context->m_params->type == FanParams::TYPE_UPPER_WAY) {
        float above = hit->m_position.y - charInfo->m_position.y;
        if (above < 0.0f) {
            above = 0.0f;
        }
        float top = 2.0f * context->m_params->z + 5.0f * std::cos(g_gameState.clock.totalTime);
        acceleration *= (top - above) / top;
    }

    hit->ReceiveCommand(new AccelerateCommand(acceleration, 4));
    context->m_hit = true;
    context->m_target = hit;
}

/* Starts the stream of a player itself (ID_PLAYER), not of its option or vehicle (name inferred):
 * sends it a ClrVelocityCommand and a Player::StreamCommand, then sets m_hit and m_target. */
static void StartStream(boost::shared_ptr<CharInfo> hit, void *arg) {
    HitContext *context = static_cast<HitContext *>(arg);

    if (context && hit->GetId() == CharInfo::ID_PLAYER) {
        hit->ReceiveCommand(new ClrVelocityCommand(4));
        hit->ReceiveCommand(new Player::StreamCommand(true, 4));
        context->m_hit = true;
        context->m_target = hit;
    }
}

Fan::Fan(Task *parent, SetAdapter *owner, ResourceKey modelKey) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_FAN, CharInfo::CATEGORY_GADGET);
    CopyFromOwner(owner);

    m_model = CreateGadgetModelInfo(modelKey, s_modelFileName);
    m_model->CreateModel(0, 0);
    m_model->SetupMotion(0);
    m_model->EnableMotionYMove();
    m_model->RequestMotion(0, 1);
    m_motion = m_model->GetMotionPlayWork(0);

    CreateColli();
    UpdateModelMatrix();

    if (m_params.disp == 0) {
        m_model->Hide();
    }
}

Fan::~Fan() {
    if (!m_effect.expired()) {
        if (boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock()) {
            effect->Deactivate();
        }

        m_effect.reset();
    }

    boost::shared_ptr<CharInfo> target(m_target.lock());

    if (target && IsPlayerInStream(target)) {
        target->ReceiveCommand(new Player::StreamCommand(false, 4));
    }
}

void Fan::UpdateBody(float dt) {
    m_flags.Reset(FLAG_BLOWING);

    if (m_model) {
        m_model->Update(dt);
    }
    if (m_charCollision) {
        m_charCollision->Update(dt);
    }

    UpdateRunning(dt);

    switch (m_state) {
    case STATE_START:
        m_state = STATE_ACTIVE;
        break;
    case STATE_ACTIVE: {
        boost::shared_ptr<CharInfo> target(m_target.lock());

        if (target && IsPlayerInStream(target)) {
            bool release = true;

            if (m_params.type == FanParams::TYPE_UPPER_WAY) {
                if (IsInRange(&target->m_position, &m_charInfo->m_position)) {
                    release = false;

                    if (!m_flags.Test(FLAG_BLOWING)) {
                        Player::PlayerBase *player =
                            dynamic_cast<Player::PlayerBase *>(target.get());

                        if (player) {
                            player->ReceiveCommand(
                                new AccelerateCommand(player->m_worldUp * -30.0f, 4));
                        }
                    }
                }

                if (!m_flags.Test(FLAG_BLOWING) && IsPlayerOnGround(target)) {
                    release = true;
                }
            } else if (m_params.type == FanParams::TYPE_SIDE_WAY) {
                if (m_flags.Test(FLAG_BLOWING)) {
                    release = false;
                }
            }

            if (release) {
                target->ReceiveCommand(new Player::StreamCommand(false, 4));
                m_target.reset();
            }
        }
        break;
    }
    case STATE_UNUSED_2:
    case STATE_UNUSED_3:
        break;
    }

    UpdateModelMatrix();
}

void Fan::ResetFromOwner(SetAdapter *owner) {
    s32 form = m_params.form;
    s32 disp = m_params.disp;

    CopyFromOwner(owner);
    UpdateModelMatrix();

    if (form != m_params.form) {
        m_charCollision.reset();
        CreateColli();
    }

    if (disp != m_params.disp) {
        if (m_params.disp != 0) {
            m_model->Show();
        } else {
            m_model->Hide();
        }
    }

    if (m_model) {
        m_model->UpdateMotion();
    }

    if (m_charCollision) {
        m_charCollision->m_colli->SetSize(m_params.x, m_params.y, m_params.z, -2);

        switch (m_params.form) {
        case FanParams::FORM_BOX: {
            Vector3 offset(0.0f, m_params.y, 0.0f);
            m_charCollision->m_colli->SetRangeCenter(&offset, -2);
            break;
        }
        case FanParams::FORM_CYLINDER: {
            Vector3 offset(0.0f, m_params.z, 0.0f);
            m_charCollision->m_colli->SetRangeCenter(&offset, -2);
            break;
        }
        }
    }
}

void Fan::UpdateDebug(float) {
    if (m_charCollision) {
        m_charCollision->DrawDebug();
    }
}

void Fan::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));

    m_state = STATE_START;
    m_timer = 0.0f;
    m_speedStep = 0.0f;
    m_speed = 1.0f;
    m_flags.Clear();
    m_flags.Set(FLAG_RUNNING);

    if (m_params.secActive > 0.0f && m_params.secNegative > 0.0f) {
        m_flags.Set(FLAG_ALTERNATING);
        m_timer = m_params.secActive;
    }

    if (m_params.type == FanParams::TYPE_UPPER_WAY) {
        m_charInfo->m_rotation.x = 0.0f;
    } else {
        m_charInfo->m_rotation.x = 90.0f * (g_pi / 180.0f);
    }

    if (m_params.type == FanParams::TYPE_SIDE_WAY && g_gameState.currentStage.stageNumber == 501) {
        m_flags.Set(FLAG_SOUND_WITHOUT_POSITION);
    }
}

void Fan::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        m_model->SetMatrix(&matrix);

        if (!m_effect.expired()) {
            if (boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock()) {
                effect->SetBaseMatrix(matrix);
            }
        }
    }
}

void Fan::OnCollision(ColliDetectArgs &args) {
    if (m_flags.Test(FLAG_RUNNING)) {
        boost::shared_ptr<CharInfo> target(
            PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position));

        if (target && !IsPlayerInStream(target)) {
            HitContext context;

            context.m_charInfo = m_charInfo;
            context.m_params = &m_params;
            ForEachPlayerHit(args, StartStream, &context);

            if (context.m_hit) {
                m_target = context.m_target;
            }
        }
    }

    if (m_flags.Test(FLAG_RUNNING)) {
        HitContext context;

        context.m_charInfo = m_charInfo;
        context.m_params = &m_params;
        ForEachPlayerHit(args, BlowChar, &context);

        if (context.m_hit) {
            m_flags.Set(FLAG_BLOWING);
        }
    }
}

void Fan::CreateColli() {
    Vector3 halfExtents = Vector3(1.0f, 1.0f, 1.0f);

    boost::shared_ptr<CharaColliBase> colli;

    switch (m_params.form) {
    case FanParams::FORM_BOX:
        colli = CharaColliManagerSingleton::Instance()->CreateBox(
            m_charInfo, halfExtents, 0x40100, CULLING_GROUP_TRIGGER, 0, g_zeroVector,
            g_zeroRotation, ROTATE_ORDER_XYZ);
        break;
    case FanParams::FORM_CYLINDER: {
        /* The original stores all three components twice: the constructor's zeros, then the
         * angles. */
        Angle3 rotation;

        rotation.Set(90.0f * (g_pi / 180.0f), 0.0f, 0.0f);
        colli = CharaColliManagerSingleton::Instance()->CreateCylinder(
            m_charInfo, 1.0f, 1.0f, 0x40100, CULLING_GROUP_TRIGGER, 0, g_zeroVector, rotation,
            ROTATE_ORDER_XYZ);
        break;
    }
    }

    m_charCollision = CreateGadgetCharCollision(colli);
    m_charCollision->m_collisionCallback =
        GadgetColliDetectCallback(boost::bind(&Fan::OnCollision, this, _1));

    m_charCollision->m_colli->SetSize(m_params.x, m_params.y, m_params.z, -2);

    switch (m_params.form) {
    case FanParams::FORM_BOX: {
        Vector3 offset(0.0f, m_params.y, 0.0f);
        m_charCollision->m_colli->SetRangeCenter(&offset, -2);
        break;
    }
    case FanParams::FORM_CYLINDER: {
        Vector3 offset(0.0f, m_params.z, 0.0f);
        m_charCollision->m_colli->SetRangeCenter(&offset, -2);
        break;
    }
    }

    m_charCollision->IgnoreCharType(CharInfo::CATEGORY_PLAYER, CharInfo::ID_INTERNAL_OPTION);
}

void Fan::UpdateRunning(float dt) {
    if (m_params.id >= 0) {
        if (SwitchManager::Instance()->GetState(m_params.id) == 1) {
            m_flags.Set(FLAG_RUNNING);
        } else {
            m_flags.Reset(FLAG_RUNNING);
        }
    }

    if (m_flags.Test(FLAG_RUNNING)) {
        if (m_effect.expired()) {
            Vector3 direction(0.0f, 0.0f, -1.0f);

            m_effect =
                PlayCommonEffect(&m_charInfo->m_position, &direction, COMMON_EFFECT_PROPWIND);
        }

        if (!m_motion.expired()) {
            m_speedStep += 0.01f;
            m_speed += m_speedStep;
            if (m_speed > 1.0f) {
                m_speed = 1.0f;
            }

            if (boost::shared_ptr<_stMtnPlayWork> motion = m_motion.lock()) {
                stMtnRequestFrameSpeed(motion.get(), 0, m_speed);
            }

            if (m_flags.Test(FLAG_SOUND_WITHOUT_POSITION)) {
                AudioManager::Instance()->Play(SE_CN26_FAN, 0, this, SE_OPTION_RENEW, 0, 2);
            } else {
                AudioManager::Instance()->Play(SE_CN26_FAN, &m_charInfo->m_position, this,
                                               SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 5);
            }
        }
    } else {
        if (!m_effect.expired()) {
            if (boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock()) {
                effect->Deactivate();
            }

            m_effect.reset();
        }

        if (!m_motion.expired()) {
            m_speedStep += 0.01f;
            m_speed -= m_speedStep;
            if (m_speed < 0.0f) {
                m_speed = 0.0f;
            }

            if (boost::shared_ptr<_stMtnPlayWork> motion = m_motion.lock()) {
                stMtnRequestFrameSpeed(motion.get(), 0, m_speed);
            }
        }
    }

    if (m_flags.Test(FLAG_ALTERNATING)) {
        m_timer -= dt;

        if (m_timer <= 0.0f) {
            if (m_flags.Test(FLAG_RUNNING)) {
                m_flags.Reset(FLAG_RUNNING);
                m_timer = m_params.secNegative;
                m_speedStep = 0.0f;
            } else {
                m_flags.Set(FLAG_RUNNING);
                m_timer = m_params.secActive;
                m_speedStep = 0.0f;
            }
        }
    }
}

bool Fan::IsInRange(Vector3 *position, Vector3 *center) {
    bool inRange = false;

    switch (m_params.form) {
    case FanParams::FORM_BOX: {
        Vector3 offset(position->x, 0.0f, position->z);
        Vector3 flatCenter(center->x, 0.0f, center->z);
        Matrix34 matrix;

        offset -= flatCenter;
        matrix.SetIdentity();
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix = matrix.Inverse();
        offset = matrix * offset;

        float halfWidth = 7.5f + m_params.x;
        float halfDepth = 7.5f + m_params.z;

        if (-halfWidth <= offset.x && offset.x <= halfWidth && -halfDepth <= offset.z &&
            offset.z <= halfDepth) {
            inRange = true;
        }
        break;
    }
    case FanParams::FORM_CYLINDER: {
        Vector3 flatPosition(position->x, 0.0f, position->z);
        Vector3 flatCenter(center->x, 0.0f, center->z);

        const Vector3 &offset = flatPosition - flatCenter;

        if (offset.Length() <= 7.5f + m_params.x) {
            inRange = true;
        }
        break;
    }
    }

    return inRange;
}

/* The names of the values of the "type", "form" and "Id" parameters, and the labels of "X", "Y"
 * and "Z" for each form. */
static const char *s_typeLabels[2] = {"type : UpperWay", "type : SideWay"};
static const char *s_formLabels[2] = {"form : Cylinder", "form : Box"};
static const char *s_xLabels[2] = {"radius", "width"};
static const char *s_yLabels[2] = {"Not in use", "height"};
static const char *s_zLabels[2] = {"height", "depth"};
static const char *s_idLabels[2] = {"Id -> Not Available", "Id -> Available"};

/* The label callback of the descriptor's "type", "form", "X", "Y", "Z" and "Id" entries (name
 * inferred): the labels of "X", "Y" and "Z" follow the form last shown. */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    static s32 s_form = FanParams::FORM_CYLINDER;

    if (cursor->m_index == 0) {
        return s_typeLabels[cursor->m_value];
    } else if (cursor->m_index == 1) {
        s_form = cursor->m_value;
        return s_formLabels[s_form];
    } else if (cursor->m_index == 2) {
        return s_xLabels[s_form];
    } else if (cursor->m_index == 3) {
        return s_yLabels[s_form];
    } else if (cursor->m_index == 4) {
        return s_zLabels[s_form];
    } else if (cursor->m_index == 9) {
        if (cursor->m_value >= 0) {
            return s_idLabels[1];
        }
        return s_idLabels[0];
    }

    return 0;
}

} // namespace Fan

void Fan::Fan::Initialize() {
    RequestResource("FAN.BIN", REQUEST_BIN);
}

void Fan::Fan::Finalize() {}

void Fan::Fan::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new Fan(parent, owner, RESOURCE_COMMON_GADGET);
}

void Fan::Fan::InitializeStage() {
    RequestResource("FAN.BIN", REQUEST_BIN);
}

void Fan::Fan::FinalizeStage() {}

void Fan::Fan::CreateStage(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new Fan(parent, owner, RESOURCE_STAGE_GADGET);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "type", 0, 0, 1, 0.0f, 0.0f, 0.0f, Fan::GetParamLabel, 0},
    {PARAM_SINT32, "form", 0, 0, 1, 0.0f, 0.0f, 0.0f, Fan::GetParamLabel, 0},
    {PARAM_SINGLE, "X", 0, 0, 0, 0.0f, 0.0f, 65536.0f, Fan::GetParamLabel, 0},
    {PARAM_SINGLE, "Y", 0, 0, 0, 0.0f, 0.0f, 65536.0f, Fan::GetParamLabel, 0},
    {PARAM_SINGLE, "Z", 0, 0, 0, 0.0f, 0.0f, 65536.0f, Fan::GetParamLabel, 0},
    {PARAM_SINGLE, "power", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "sec_active", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "sec_negative", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "disp", 1, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "Id", -1, -1, 255, 0.0f, 0.0f, 0.0f, Fan::GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo g_fanGadgetTypeInfo = {
    "FAN", Fan::Fan::Initialize, Fan::Fan::Finalize, Fan::Fan::Create, 0, 0, 0x1A, 1, 0,
    10,    s_paramInfo,
};

GadgetTypeInfo g_fanStageGadgetTypeInfo = {
    "FAN STAGE",
    Fan::Fan::InitializeStage,
    Fan::Fan::FinalizeStage,
    Fan::Fan::CreateStage,
    0,
    0,
    0x2594,
    1,
    0,
    10,
    s_paramInfo,
};
