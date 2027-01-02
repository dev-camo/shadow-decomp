/* The NOBI_KUSA gadget (class described in StretchGrass.h). File name inferred from the
 * class's namespace. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The draw layer's callback and the character info's command handler are boost::function objects
 * built with boost::bind(&SetStretchGrass::method, this, _1); their managers, invokers and copy
 * functions come from the boost headers. */
/* GadgetTypeInfo.h and FrameRotationAxes.h come first: the unit's .rodata starts with the type
 * names of NumEdit.h, which the first one includes, and the axes, and the zero templates of
 * ToRwV3d.h (USA (GUPE8P) 0x804C11C0) and the type names of CharaColliBase.h, which come with
 * StretchGrass.h, follow them.
 * Matching workaround: EffectUtility.h is included only for its zero template, the next in .rodata
 * (0x804C124C). Revisit when the header from which the original has it is found. */
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/FrameRotationAxes.h"
#include "Game/Gadget/GadgetCallback.h"
#include "Game/Gadget/Castle/StretchGrass.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Effect/EffectUtility.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerBehaviorExternalControl.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/CollisionResultList.h"
#include "Game/System/ClumpUtility.h"
#include "Game/System/RpAtomicMCC.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "rw/rpdmorph.h"
#include "rw/rpworld.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <cmath>

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Collision::CollisionResultList;

/* The name the draw layer is created with. */
static const char *s_layerName = "SetStretchGrass";

const char *StretchGrass::SetStretchGrass::s_name = "SetStretchGrass";

/* Half a turn, added to the y angle of the launch angles. */
static const float s_halfTurn = DegreesToRadians(180.0f);

/* Launch speeds for the levels 0 to 7; a level in between is interpolated (name inferred). */
static const float s_launchSpeeds[8] = {2000.0f, 2200.0f, 2400.0f, 2600.0f,
                                        2800.0f, 3000.0f, 3200.0f, 3400.0f};

/* The state of the grass that last took a character (inferred): set by CatchOrLaunchChar, cleared
 * by the descriptor's first hook. Only that grass is drawn with its morph clump. */
static StretchGrass::StretchGrassState *s_activeState;

/* What CatchOrLaunchChar needs to know about the grass (name inferred). */
struct StretchGrassHitContext {
    /* 0x00 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x08 */ const StretchGrass::StretchGrassParams *m_params;
    /* 0x0C */ StretchGrass::StretchGrassState *m_state;
    /* 0x10 */ const Vector3 *m_launchPosition;
    /* 0x14 */ const Angle3 *m_launchAngles;
};
CHECK_SIZEOF(StretchGrassHitContext, 0x18);

/* The atomic callback of OnDraw (name inferred): sets every delta morph target weight of the atomic
 * to the value that data points to, and the radius of its bounding sphere to 500. */
static RpAtomic *SetAtomicMorphWeight(RpAtomic *atomic, void *data) {
    if (atomic->geometry) {
        RwInt32 numTargets = RpDMorphGeometryGetNumDMorphTargets(atomic->geometry);

        if (numTargets > 0) {
            RwReal *weights = RpDMorphAtomicGetDMorphValues(atomic);

            for (RwInt32 i = 0; i < numTargets; i++) {
                *weights++ = *static_cast<RwReal *>(data);
            }
        }
    }

    RwSphere *sphere = RpAtomicGetBoundingSphere(atomic);

    if (sphere) {
        sphere->radius = 500.0f;
    }
    return atomic;
}

/* The touch of a player (name inferred). A waiting grass starts to stretch and takes the player's
 * control; a grass that springs back launches the player once, from its tip, at the speed of its
 * level and along its direction turned by "angle" about the x axis. */
static void CatchOrLaunchChar(boost::shared_ptr<CharInfo> hit, void *arg) {
    StretchGrassHitContext *context = static_cast<StretchGrassHitContext *>(arg);

    if (context) {
        boost::shared_ptr<GadgetCharInfo> grassInfo = context->m_charInfo.lock();

        if (!grassInfo) {
            return;
        }

        if (context->m_state->m_mode == StretchGrass::StretchGrassState::MODE_WAITING) {
            context->m_state->m_mode = StretchGrass::StretchGrassState::MODE_STRETCHING;
            context->m_state->m_speed = 0.063f;
            context->m_state->m_released = false;
            s_activeState = context->m_state;
            hit->ReceiveCommand(new Player::StartExternalControlCommand(
                boost::weak_ptr<CharInfo>(context->m_charInfo), context->m_launchPosition,
                context->m_launchAngles, Player::Behavior::ExternalControl::CONTROL_CAN_JUMP, 4));
            hit->ReceiveCommand(
                new Player::SetMotionCommand(Player::PlayerMotion::STATE_FALL, 0.0f, 4));
        } else if (context->m_state->m_mode == StretchGrass::StretchGrassState::MODE_STRETCHING ||
                   context->m_state->m_mode == StretchGrass::StretchGrassState::MODE_HOLDING) {
            /* Stretching or holding: the grass already carries a character. The original tests
             * these two modes before MODE_SPRINGING_BACK although nothing happens for them. */
        } else if (context->m_state->m_mode ==
                       StretchGrass::StretchGrassState::MODE_SPRINGING_BACK &&
                   !context->m_state->m_released) {
            hit->ReceiveCommand(new Player::IgnoreInputCommand(
                Player::IgnoreInputCommand::KIND_INPUT, context->m_params->sec));
            hit->ReceiveCommand(new ClrVelocityCommand(4));
            hit->ReceiveCommand(new SetPositionCommand(grassInfo->m_position, 4));

            float level = context->m_params->level;
            int index = (int)level;
            float speed = s_launchSpeeds[index];

            if (index < 7) {
                /* The step to the next entry is formed in a variable of its own in two statements
                 * (spelling inferred): the original keeps the entry and the step in one register
                 * while the index is converted, and reuses one stack slot for its conversions,
                 * which the step written inside the last expression does not give. */
                float step = s_launchSpeeds[index + 1];
                step -= speed;
                speed += step * (level - index);
            }

            Matrix34 matrix;

            matrix = g_identityMatrix;
            matrix.RotateY(grassInfo->m_rotation.y);
            matrix.RotateX(grassInfo->m_rotation.x);
            matrix.RotateZ(grassInfo->m_rotation.z);
            matrix.RotateX(context->m_params->angle * (g_pi / 180.0f));

            Vector3 direction(0.0f, 0.0f, 1.0f);

            direction = matrix.TransformPoint(direction);
            direction *= speed;

            hit->ReceiveCommand(new SetVelocityCommand(direction, 4));
            hit->ReceiveCommand(new Player::LaunchCommand(0, 4));

            GadgetUtility::StartVibration(boost::weak_ptr<CharInfo>(hit), 5);

            context->m_state->m_released = true;
        }
    }
}

namespace StretchGrass {

SetStretchGrass::SetStretchGrass(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_STRETCH_GRASS, CharInfo::CATEGORY_GADGET);
    m_charInfo->m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit);
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&SetStretchGrass::OnCommand, this, _1));

    m_colli = CharaColliManagerSingleton::Instance()->CreateSphere(
        m_charInfo, 10.0f, 0x40000, CULLING_GROUP_TRIGGER, 0, g_zeroVector);

    m_layer =
        CreateNamedRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Opeq), s_layerName);
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&SetStretchGrass::OnDraw, this, _1));

    m_model.m_clump = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "JG0404STRETCH.DFF"));
    m_model.m_clumpOne = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "JG0404STRETCHONE.DFF"));
    m_model.m_animation = static_cast<RpDMorphAnimation *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "JG0404STRETCH.DMA"));
    m_model.m_state = &m_state;
    m_model.m_stretch = 0.0f;
    objRpClumpForAllGeometrysToIgnoreLights(m_model.m_clump);
    objRpClumpForAllGeometrysToIgnoreLights(m_model.m_clumpOne);
    SetClumpDMorphAnimation(m_model.m_clump, m_model.m_animation);

    m_target = Target::Create(Target::Status::Homing);

    ReadOwner(m_owner);
    UpdateTarget();
}

SetStretchGrass::~SetStretchGrass() {
    Target::Release(m_target);
    if (m_colli) {
        CharaColliManagerSingleton::Instance()->Release(&m_colli);
    }
}

void SetStretchGrass::UpdateBody(float dt) {
    bool moved = false;

    switch (m_state.m_mode) {
    case StretchGrassState::MODE_NEW:
        m_state.m_mode = StretchGrassState::MODE_WAITING;
        break;
    case StretchGrassState::MODE_WAITING:
        break;
    case StretchGrassState::MODE_STRETCHING:
        m_state.m_speed += 0.005f;
        m_state.m_stretch += m_state.m_speed;
        if (m_state.m_stretch > m_params.length) {
            m_state.m_stretch = m_params.length;
            m_state.m_mode = StretchGrassState::MODE_HOLDING;
            m_state.m_timer = m_params.charge;
        } else {
            AudioManager::Instance()->Play(SE_Z5049_GRASSEXPANSION, 0, this, SE_OPTION_RENEW, 0, 2);
        }
        moved = true;
        break;
    case StretchGrassState::MODE_SPRINGING_BACK: {
        const float minStretch = -0.36f;

        m_state.m_stretch -= 0.42f;
        if (m_state.m_stretch < minStretch) {
            m_state.m_stretch = minStretch;
            m_state.m_mode = StretchGrassState::MODE_SWINGING;
        }
        moved = true;
        break;
    }
    case StretchGrassState::MODE_SWINGING:
        m_state.m_stretch *= 0.93f;
        m_state.m_stretch *= -1.0f;
        if (std::fabs(m_state.m_stretch) < 0.001f) {
            m_state.m_stretch = 0.0f;
            m_state.m_mode = StretchGrassState::MODE_WAITING;
        }
        moved = true;
        break;
    case StretchGrassState::MODE_HOLDING:
        m_state.m_timer -= dt;
        /* The original keeps both arms, each with its own sound call and mode store. */
        if (m_state.m_released) {
            AudioManager::Instance()->Play(SE_Z5050_GRASSCONTRACTION, 0, 0);
            m_state.m_mode = StretchGrassState::MODE_SPRINGING_BACK;
        } else if (m_state.m_timer <= 0.0f) {
            AudioManager::Instance()->Play(SE_Z5050_GRASSCONTRACTION, 0, 0);
            m_state.m_mode = StretchGrassState::MODE_SPRINGING_BACK;
        }
        moved = true;
        break;
    }

    if (moved && m_layer) {
        m_model.m_stretch = m_state.m_stretch;
    }

    if (m_charInfo) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_state.m_position);
        matrix.RotateY(m_state.m_rotation.y);
        matrix.RotateX(m_state.m_rotation.x);
        matrix.RotateZ(m_state.m_rotation.z);

        Vector3 tip(0.0f, 0.0f, -50.0f * m_state.m_stretch);

        /* Not written with operator*: the original loads m_charInfo before the call (USA (GUPE8P)
         * 0x8014C350), and with the operator the compiler loads it after the call. */
        m_charInfo->m_position = matrix.TransformPoint(tip);

        Vector3 launch(0.0f, 0.0f, -50.0f * m_state.m_stretch - 5.0f);

        m_launchPosition = matrix.TransformPoint(launch);

        m_launchAngles = m_state.m_rotation;
        m_launchAngles.y += s_halfTurn;
    }

    if (m_colli) {
        CollisionResultList *hits = m_colli->GetHits();

        if (hits && hits->Size() > 0) {
            ColliDetectArgs args;

            /* The constructor has already cleared both members; the original stores them again. */
            args.m_hits = hits;
            args.m_model = 0;

            StretchGrassHitContext context;

            context.m_charInfo = m_charInfo;
            context.m_params = &m_params;
            context.m_state = &m_state;
            context.m_launchPosition = &m_launchPosition;
            context.m_launchAngles = &m_launchAngles;
            ForEachPlayerCharacterHit(args, CatchOrLaunchChar, &context);
        }
    }
}

void SetStretchGrass::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateTarget();

    /* Queues a debug line from the grass along its launch direction (behaviour inferred). */
    Vector3 start(0.0f, 0.0f, 0.0f);
    Vector3 end(0.0f, 0.0f, 1000000.0f);
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_state.m_position);
    matrix.RotateY(m_state.m_rotation.y);
    matrix.RotateX(m_state.m_rotation.x);
    matrix.RotateZ(m_state.m_rotation.z);
    matrix.RotateX(DegreesToRadians(m_params.angle));

    start = matrix.TransformPoint(start);

    end = matrix.TransformPoint(end);
    DrawDebugLine(Line(start, end), g_defaultDebugColor);

    if (m_colli) {
        m_colli->DrawDebug();
    }
}

void SetStretchGrass::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_state.m_position);
    owner->GetRotation(&m_state.m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));

    if (m_charInfo) {
        m_charInfo->m_position = m_state.m_position;
        m_charInfo->m_rotation = m_state.m_rotation;
    }
}

void SetStretchGrass::UpdateTarget() {
    if (m_target) {
        m_target->SetPosition(m_charInfo->m_position);
    }
}

void SetStretchGrass::OnDraw(RednerDrawArgs &args) {
    StretchGrassModel *model = &m_model;

    RwSphere sphere;

    sphere.radius = 1000.0f;
    sphere.center.x = model->m_state->m_position.x;
    sphere.center.y = model->m_state->m_position.y;
    sphere.center.z = model->m_state->m_position.z;

    if (RwCameraFrustumTestSphere(RwEngineInstance->curCamera, &sphere)) {
        if (model->m_state == s_activeState && model->m_stretch != 0.0f) {
            float weight = model->m_stretch;

            RpClumpForAllAtomics(model->m_clump, SetAtomicMorphWeight, &weight);

            RwFrame *frame = static_cast<RwFrame *>(model->m_clump->object.parent);

            RotateZ(frame, rwCOMBINEREPLACE, model->m_state->m_rotation.z);
            RotateX(frame, rwCOMBINEPOSTCONCAT, model->m_state->m_rotation.x);
            RotateY(frame, rwCOMBINEPOSTCONCAT, model->m_state->m_rotation.y);
            RwFrameTranslate(frame, &sphere.center, rwCOMBINEPOSTCONCAT);
            RpClumpRender(model->m_clump);
        } else {
            RwFrame *frame = static_cast<RwFrame *>(model->m_clumpOne->object.parent);

            RotateZ(frame, rwCOMBINEREPLACE, model->m_state->m_rotation.z);
            RotateX(frame, rwCOMBINEPOSTCONCAT, model->m_state->m_rotation.x);
            RotateY(frame, rwCOMBINEPOSTCONCAT, model->m_state->m_rotation.y);
            RwFrameTranslate(frame, &sphere.center, rwCOMBINEPOSTCONCAT);
            RpClumpRender(model->m_clumpOne);
        }
    }
}

void SetStretchGrass::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_LEAVE:
        m_state.m_released = true;
        break;
    }
}

} // namespace StretchGrass

void StretchGrass::SetStretchGrass::Initialize() {
    RequestResource("JG0404STRETCH.DFF", REQUEST_FILE);
    RequestResource("JG0404STRETCHONE.DFF", REQUEST_FILE);
    RequestResource("JG0404STRETCH.DMA", REQUEST_FILE);
    s_activeState = 0;
}

void StretchGrass::SetStretchGrass::Finalize() {}

void StretchGrass::SetStretchGrass::Create(SetAdapter *owner) {
    new SetStretchGrass(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "level", 0, 0, 0, 0.0f, 0.0f, 7.0f, GetParamName, 0},
    {PARAM_SINGLE, "angle", 0, 0, 0, 0.0f, 0.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "sec", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "length", 0, 0, 0, 4.0f, 1.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "charge", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_stretchGrassGadgetTypeInfo = {
    "NOBI_KUSA",
    StretchGrass::SetStretchGrass::Initialize,
    StretchGrass::SetStretchGrass::Finalize,
    StretchGrass::SetStretchGrass::Create,
    0,
    0,
    0x1137,
    1,
    0,
    10,
    s_paramInfo,
};
