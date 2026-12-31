/* The GoalRing gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The model's collision callback is a boost::function object built with
 * boost::bind(&GoalRing::OnCollision, this, _1); its manager, invoker and copy functions come from
 * the boost headers. */
#include "Game/Gadget/Common/GoalRing.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectLauncher.h"
#include "Game/Gadget/GadgetCallback.h"
#include "Game/Gadget/GadgetCommonData.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/GameState/GameState.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

/* The colour effect id of each colour, -1 for none (name inferred). */
static const s32 s_colorEffectIds[] = {COMMON_EFFECT_EMERALD_BLUE,   COMMON_EFFECT_EMERALD_GREEN,
                                       COMMON_EFFECT_EMERALD_PURPLE, COMMON_EFFECT_EMERALD_RED,
                                       COMMON_EFFECT_EMERALD_AQUA,   COMMON_EFFECT_EMERALD_YELLOW,
                                       COMMON_EFFECT_EMERALD_WHITE,  -1};

/* The touch of a player completes the goal mission (name inferred). context is the address of
 * OnCollision's flag, which it sets. */
static void CompleteMission(boost::shared_ptr<CharInfo> hit, void *context) {
    bool *touched = static_cast<bool *>(context);

    if (touched) {
        *touched = true;
        MissionManager::Instance()->CompleteGoalMission();
    }
}

namespace GoalRing {

const char *GoalRing::s_name = "GoalRing";

GoalRing::GoalRing(Task *parent, SetAdapter *owner) : Gadget(parent, owner), m_color(0) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_GOAL_RING, CharInfo::CATEGORY_GADGET);
    CopyFromOwner(m_owner);
    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, "GOALRING.BIN");
    m_shownColor = m_color;
    m_model->CreateModel(m_shownColor, 0);
    m_model->EnableCollisionSetting("ring", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->m_collisionCallback =
        ColliDetectCallback(boost::bind(&GoalRing::OnCollision, this, _1));
    m_model->SetupMotion("ring");
    m_model->EnableMotionLoop("ring");
    m_model->RequestMotion("ring");
    m_model->EnableMotionYMove();
    m_effect = PlayCommonEffect(&m_charInfo->m_position, COMMON_EFFECT_TWINKLE_B);

    if (s_colorEffectIds[m_shownColor] != -1) {
        m_colorEffect =
            LaunchEffectAtRotation(EFFECT_LAUNCHER_COMMON, &m_charInfo->m_position,
                                   &m_charInfo->m_rotation, s_colorEffectIds[m_shownColor], 0);
    }

    m_sound = PlayLoopFollowing(SE_SY13_GOALRING, &m_charInfo->m_position, this);
    SetColorEffect(m_shownColor);
    UpdatePositions();
}

GoalRing::~GoalRing() {
    m_sound.Stop();

    if (!m_colorEffect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_colorEffect.lock());

        if (effect) {
            effect->Deactivate();
        }

        m_colorEffect.reset();
    }

    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        if (effect) {
            effect->Deactivate();
        }

        m_effect.reset();
    }
}

void GoalRing::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    UpdatePositions();
}

void GoalRing::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdatePositions();

    if (m_model) {
        m_model->UpdateMotion();
        m_model->DrawDebug();

        if (m_color != m_shownColor) {
            m_shownColor = m_color;
            SetColorEffect(m_shownColor);
        }
    }
}

void GoalRing::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_color, sizeof(m_color));
}

void GoalRing::UpdatePositions() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        m_model->SetMatrix(&matrix);
    }

    if (!m_colorEffect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_colorEffect.lock());

        if (effect) {
            effect->SetBasePosition(m_charInfo->m_position);
        }
    }

    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        if (effect) {
            effect->SetBasePosition(m_charInfo->m_position);
        }
    }

    if (m_sound.m_owner) {
        m_sound.SetPosition(&m_charInfo->m_position);
    }
}

void GoalRing::OnCollision(ColliDetectArgs &args) {
    bool touched = false;

    ForEachPlayerHit(args, CompleteMission, &touched);

    if (touched) {
        if (m_model) {
            m_model->DisableCollisionCallbacks();
        }

        m_sound.Stop();

        if (m_color != 7) {
            g_gameState.currentStage.goalTouched = true;
        }
    }
}

void GoalRing::SetColorEffect(int color) {
    if (m_model) {
        if (!m_colorEffect.expired()) {
            boost::shared_ptr<Effect::System::EffectElement> effect(m_colorEffect.lock());

            if (effect) {
                effect->Deactivate();
            }
        }

        if (s_colorEffectIds[m_shownColor] != -1) {
            m_colorEffect =
                LaunchEffectAtRotation(EFFECT_LAUNCHER_COMMON, &m_charInfo->m_position,
                                       &m_charInfo->m_rotation, s_colorEffectIds[color], 0);
        }
    }
}

} // namespace GoalRing

void GoalRing::GoalRing::Initialize() {
    RequestResource("GOALRING.BIN", REQUEST_BIN);
}

void GoalRing::GoalRing::Finalize() {}

void GoalRing::GoalRing::Create(SetAdapter *owner) {
    new GoalRing(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "color", 0, 0, 7, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_goalRingGadgetTypeInfo = {
    "GOALRING",
    GoalRing::GoalRing::Initialize,
    GoalRing::GoalRing::Finalize,
    GoalRing::GoalRing::Create,
    0,
    0,
    0x14,
    1,
    0,
    10,
    s_paramInfo,
};
