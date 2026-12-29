/* FootingBreak (class name from RTTI; the gadget's descriptor has the same name): a footing that
 * hovers until the state of its com id becomes 1, waits, and then moves one part by
 * "MoveLength" while the other part stays and hovers; for type 0 (Burst) it then breaks with the
 * clump A10603FOOTINGBREAKFLOAT_BRK.DFF, for type 1 (Hover) both parts keep hovering (behaviour
 * inferred). File name inferred from the class. Method names marked "(name inferred)" are not
 * original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include <cmath>
#include <cstring>
/* TNumEdit.h comes before CharaColliBaseCharInfo.h, in the order their names appear in the unit's
 * .rodata (alphabetical order would reverse them). */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/FootingBreak.h"
#include "Game/CharCommandUnit.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetCrash3D.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GadgetUtility.h"
#include "Game/CharCommonCommand.h"
#include "Game/SharedConstants.h"
#include "Game/SwitchManager.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"
#include "Game/NearZero.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Sonicteam::System::Geometry::Line;

/* Places position on the way from start by delta, eased with a half cosine over the duration; at
 * the end once the time reaches the duration or the duration is 0 (name inferred). */
static void ApplyMove(Vector3 *position, const Vector3 *start, const Vector3 *delta, float time,
                      float duration) {
    if (time >= duration || duration == 0.0f) {
        *position = *start + *delta;
    } else {
        float phase = time / duration;
        float wave = std::cos(phase * g_pi);
        *position = *start + *delta * (0.5f * (1.0f - wave));
    }
}

/* Places position at base, raised by half the height times the sine of the time over the period
 * (scaled to half a turn); just at base when the period is about 0 (name inferred). */
static void ApplyHover(Vector3 *position, const Vector3 *base, float height, float time,
                       float period) {
    if (IsNearZero(period)) {
        *position = *base;
    } else {
        float phase = time / period;
        float wave = std::sin(phase * g_pi);
        float offset = 0.5f * (wave * height);

        *position = *base;
        position->y += offset;
    }
}

/* The clump that is shown when the footing breaks (name inferred). */
static const char *s_breakClumpName = "A10603FOOTINGBREAKFLOAT_BRK.DFF";

const char *FootingBreak::s_name = "FootingBreak";

FootingBreak::FootingBreak(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_alpha(1.0f), m_alpha2(1.0f), m_state(STATE_NONE) {
    m_name = s_name;

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_FOOTING_BREAK, CharInfo::CATEGORY_GADGET);
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&FootingBreak::OnCommand, this, _1));

    m_charInfo2 = CreateGadgetCharInfo(CharInfo::ID_FOOTING_BREAK_2, CharInfo::CATEGORY_GADGET);
    m_charInfo2->PrepareReceiveCommand();
    m_charInfo2->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&FootingBreak::OnCommand2, this, _1));

    ReadOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "FOOTINGBREAK.BIN");
    m_model2 = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "FOOTINGBREAK.BIN");
    SetState(STATE_HOVERING);
}

FootingBreak::~FootingBreak() {
    m_sound.Stop();
}

void FootingBreak::Initialize() {
    RequestResource("FOOTINGBREAK.BIN", REQUEST_BIN);
}

void FootingBreak::Finalize() {}

void FootingBreak::Create(SetAdapter *owner) {
    new FootingBreak(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void FootingBreak::UpdateBody(float dt) {
    switch (m_state) {
    case STATE_HOVERING:
        m_hoverTime += dt;
        ApplyHover(&m_charInfo->m_position, &m_hoverBase, m_params.hoverLength, m_hoverTime,
                   m_params.hoverSec);
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            SetState(STATE_WAITING);
        }
        break;

    case STATE_WAITING:
        m_timer += dt;
        m_hoverTime += dt;
        ApplyHover(&m_charInfo->m_position, &m_hoverBase, m_params.hoverLength, m_hoverTime,
                   m_params.hoverSec);
        if (m_timer >= m_params.waitSec) {
            AudioManager::Instance()->Play(SE_Z7062_SCAFFOLDOWN2, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            SetState(STATE_SHAKING_WHOLE);
        }
        break;

    case STATE_SHAKING_WHOLE:
        if (m_particleCtrl.get() == 0) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;

            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
            m_particleCtrl->Play(-1);
        }
        m_timer += dt;
        if (m_timer >= 2.0f) {
            AudioManager::Instance()->Play(SE_Z7062_SCAFFOLDOWN2, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            SetState(STATE_MOVING);
            UpdateModel2Matrix();
            m_model2->Update(dt);
        }
        break;

    case STATE_MOVING:
        if (m_particleCtrl.get() == 0) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;

            weakParticleCtrl.ptr = m_particleCtrl;
            m_model2->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
            m_particleCtrl->Play(-1);
        }
        m_timer += dt;
        ApplyMove(&m_charInfo->m_position, &m_moveStart, &m_moveDelta, m_timer, m_params.moveSec);
        m_hoverTime += dt;
        ApplyHover(&m_charInfo2->m_position, &m_hoverBase, m_params.hoverLength, m_hoverTime,
                   m_params.hoverSec);
        if (m_timer >= m_params.moveSec) {
            if (m_params.type == TYPE_BURST) {
                SetState(STATE_SHAKING_FLOAT);
            } else {
                SetState(STATE_HOVERING_SPLIT);
            }
        }
        UpdateModel2Matrix();
        m_model2->Update(dt);
        break;

    case STATE_SHAKING_FLOAT:
        m_timer += dt;
        m_hoverTime += dt;
        ApplyHover(&m_charInfo2->m_position, &m_hoverBase, m_params.hoverLength, m_hoverTime,
                   m_params.hoverSec);
        if (m_timer >= 1.0f) {
            AudioManager::Instance()->Play(SE_Z7062_SCAFFOLDOWN2, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            SetState(STATE_BROKEN);
        }
        UpdateModel2Matrix();
        m_model2->Update(dt);
        break;

    case STATE_BROKEN:
        m_hoverTime += dt;
        ApplyHover(&m_charInfo2->m_position, &m_hoverBase, m_params.hoverLength, m_hoverTime,
                   m_params.hoverSec);
        UpdateModel2Matrix();
        m_model2->Update(dt);
        break;

    case STATE_HOVERING_SPLIT:
        m_hoverTime2 += dt;
        ApplyHover(&m_charInfo->m_position, &m_hoverBase2, m_params.hoverLength, m_hoverTime2,
                   m_params.hoverSec);
        m_hoverTime += dt;
        ApplyHover(&m_charInfo2->m_position, &m_hoverBase, m_params.hoverLength, m_hoverTime,
                   m_params.hoverSec);
        UpdateModel2Matrix();
        m_model2->Update(dt);
        break;
    }

    UpdateModelMatrix();
    m_model->Update(dt);
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->Update(dt);
    }
}

void FootingBreak::ResetFromOwner(SetAdapter *owner) {
    FootingBreakParams previous = m_params;
    u8 previousComId = m_comId;

    Vector3 previousPosition = m_charInfo->m_position;
    ReadOwner(owner);
    if (memcmp(&previous, &m_params, sizeof(m_params)) != 0 || previousComId != m_comId ||
        !IsNearEqual(previousPosition, m_charInfo->m_position)) {
        SetState(STATE_HOVERING);
    }

    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();

    /* Draws debug lines along the move and from half the hover length below the position up to
     * the position (behaviour inferred). */

    Line moveLine(m_charInfo->m_position,
                  m_charInfo->m_position +
                      Vector3(m_params.moveLengthX, m_params.moveLengthY, m_params.moveLengthZ));

    DrawDebugLine(moveLine, 5.0f, g_defaultDebugColor);

    Vector3 hoverLow = m_charInfo->m_position;
    Vector3 hoverHigh = m_charInfo->m_position;
    hoverLow.y -= 0.5f * m_params.hoverLength;
    hoverHigh.y = hoverLow.y + 0.5f * m_params.hoverLength;

    Line hoverLine(hoverLow, hoverHigh);

    DrawDebugLine(hoverLine, 5.0f, ColorARGB(0xC0, 0xFF, 0xFF, 0x00));
}

void FootingBreak::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
    owner->GetParams(&m_params, sizeof(m_params));
}

void FootingBreak::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);
    m_model->SetMatrix(&matrix);
}

void FootingBreak::UpdateModel2Matrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo2->m_position);
    matrix.RotateY(m_charInfo2->m_rotation.y);
    matrix.RotateX(m_charInfo2->m_rotation.x);
    matrix.RotateZ(m_charInfo2->m_rotation.z);
    m_model2->SetMatrix(&matrix);
}

void FootingBreak::SetState(State state) {
    switch (m_state) {
    case STATE_SHAKING_WHOLE:
    case STATE_SHAKING_FLOAT:
        m_sound.Stop();
        break;
    }

    switch (state) {
    case STATE_HOVERING:
        m_hoverTime = 0.0f;
        m_owner->GetPosition(&m_hoverBase);
        break;

    case STATE_WAITING:
        m_timer = 0.0f;
        break;

    case STATE_SHAKING_WHOLE:
        m_timer = 0.0f;
        m_sound = PlayLoopAt(SE_Z7061_SCAFFOLDOWN1_LP, &m_charInfo->m_position, this);
        break;

    case STATE_MOVING: {
        Vector3 end;
        Vector3 move(m_params.moveLengthX, m_params.moveLengthY, m_params.moveLengthZ);

        m_moveStart = m_charInfo->m_position;
        m_owner->GetPosition(&end);
        end += move;
        m_moveDelta = end - m_moveStart;
        m_timer = 0.0f;
        m_charInfo2->m_position = m_charInfo->m_position;
        m_charInfo2->m_rotation = m_charInfo->m_rotation;
        break;
    }

    case STATE_SHAKING_FLOAT:
        m_timer = 0.0f;
        m_sound = PlayLoopAt(SE_Z7061_SCAFFOLDOWN1_LP, &m_charInfo->m_position, this);
        break;

    case STATE_HOVERING_SPLIT:
        m_owner->GetPosition(&m_hoverBase2);
        m_hoverBase2.x += m_params.moveLengthX;
        m_hoverBase2.y += m_params.moveLengthY;
        m_hoverBase2.z += m_params.moveLengthZ;
        m_hoverTime2 = 0.0f;
        break;
    }

    SetupModels(m_state, state);
    m_state = state;
}

void FootingBreak::SetupModels(State previousState, State state) {
    switch (previousState) {
    case STATE_HOVERING:
    case STATE_WAITING:
        m_model->DisableAllCollisionSettings();
        m_model->DeleteAllModels();
        break;

    case STATE_SHAKING_WHOLE:
        m_model->ReleaseAllMotions();
        m_model->DisableAllCollisionSettings();
        m_model->DeleteAllModels();
        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->Stop();
            m_particleCtrl.reset();
        }
        break;

    case STATE_SHAKING_FLOAT:
        m_model->ReleaseAllMotions();
        m_model->DisableAllCollisionSettings();
        m_model->DeleteAllModels();
        m_model2->DisableAllCollisionSettings();
        m_model2->DeleteAllModels();
        break;

    case STATE_MOVING:
        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->Stop();
            m_particleCtrl.reset();
        }
        m_model->DisableAllCollisionSettings();
        m_model->DeleteAllModels();
        m_model2->DisableAllCollisionSettings();
        m_model2->DeleteAllModels();
        break;

    case STATE_HOVERING_SPLIT:
        m_model->DisableAllCollisionSettings();
        m_model->DeleteAllModels();
        m_model2->DisableAllCollisionSettings();
        m_model2->DeleteAllModels();
        break;

    case STATE_BROKEN:
        m_model2->DisableAllCollisionSettings();
        m_model2->DeleteAllModels();
        break;
    }

    switch (state) {
    case STATE_HOVERING:
    case STATE_WAITING:
        m_model->CreateModel(0, 1);
        m_model->EnableCollisionSetting(0, m_charInfo);
        m_model->EnableCollisionSetting(1, m_charInfo);
        break;

    case STATE_SHAKING_WHOLE:
        m_model->CreateModel(0, 1);
        m_model->SetupMotion(0);
        m_model->EnableMotionLoop(0);
        m_model->EnableCollisionSetting(0, m_charInfo, 0);
        m_model->EnableCollisionSetting(1, m_charInfo, 0);
        m_model->RequestMotion(0);
        m_particleCtrl.reset();
        break;

    case STATE_SHAKING_FLOAT:
        m_model->CreateModel(1, 1);
        m_model->SetupMotion(1);
        m_model->EnableMotionLoop(1);
        m_model->EnableCollisionSetting(2, m_charInfo, 1);
        m_model->EnableCollisionSetting(3, m_charInfo, 1);
        m_model->RequestMotion(1);
        m_model2->CreateModel(2, 1);
        m_model2->EnableCollisionSetting(4, m_charInfo2);
        break;

    case STATE_MOVING:
        m_model->CreateModel(1, 1);
        m_model->EnableCollisionSetting(2, m_charInfo);
        m_model->EnableCollisionSetting(3, m_charInfo);
        m_model2->CreateModel(2, 1);
        m_model2->EnableCollisionSetting(4, m_charInfo2);
        m_particleCtrl.reset();
        break;

    case STATE_HOVERING_SPLIT:
        m_model->CreateModel(1, 0);
        m_model->EnableCollisionSetting(2, m_charInfo);
        m_model->EnableCollisionSetting(3, m_charInfo);
        m_model2->CreateModel(2, 0);
        m_model2->EnableCollisionSetting(4, m_charInfo2);
        break;

    case STATE_BROKEN: {
        m_model2->CreateModel(2, 0);
        m_model2->EnableCollisionSetting(4, m_charInfo2);

        EffectCrash3DRParams effect(m_charInfo, 0);

        effect.clump = static_cast<RpClump *>(
            ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, s_breakClumpName));
        effect.groundY = m_charInfo->m_position.y;
        effect.speed = 1.0f;
        effect.bounce = 0;
        effect.playsEffects = 1;
        SetEffectCrash3D_R(&effect);
        break;
    }
    }
}

void FootingBreak::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_SET_TRANSPARENT: {
        SetTransparentCommand &transparent = static_cast<SetTransparentCommand &>(command);

        m_alpha = transparent.m_alpha;
        if (transparent.m_enable) {
            m_model->SetOpacity(m_alpha);
        } else {
            m_model->ResetOpacity();
        }
        break;
    }
    }
    command.m_flags |= CharCommand::FLAG_RECEIVED;
}

void FootingBreak::OnCommand2(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_SET_TRANSPARENT: {
        SetTransparentCommand &transparent = static_cast<SetTransparentCommand &>(command);

        m_alpha2 = transparent.m_alpha;
        if (transparent.m_enable) {
            m_model2->SetOpacity(m_alpha2);
        } else {
            m_model2->ResetOpacity();
        }
        break;
    }
    }
    command.m_flags |= CharCommand::FLAG_RECEIVED;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "Type 0:Burst 1:Hover", FootingBreak::TYPE_BURST, FootingBreak::TYPE_BURST,
     FootingBreak::TYPE_HOVER, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "WaitSec", 0, 0, 0, 2.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "HoverLength point", 0, 0, 0, 20.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "HoverSec", 0, 0, 0, 6.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveLengthX point", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveLengthY point", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveLengthZ point", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveSec", 0, 0, 0, 5.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_footingBreakGadgetTypeInfo = {
    "FootingBreak",
    FootingBreak::Initialize,
    FootingBreak::Finalize,
    FootingBreak::Create,
    0,
    0,
    0x189E,
    1,
    0,
    10,
    s_paramInfo,
};
