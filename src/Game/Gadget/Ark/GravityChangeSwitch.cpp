/* The GravityChangeSwitch gadget (behaviour in the class comment). File name inferred from the
 * class. Method names marked "(name inferred)" are not original.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The model's collision callback is a boost::function object built with
 * boost::bind(&GravityChangeSwitch::OnCollision, this, _1); its manager, invoker and copy functions
 * come from the boost headers. */
#include "Game/Gadget/Ark/GravityChangeSwitch.h"
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetCollision.h"
#include "Game/Gadget/GadgetStageData.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Stage/StageEffectId.h"
#include "Game/Stage/StageGravity.h"
#include "Game/Gadget/SwitchManager.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Sonicteam::System::Geometry::Line;

const char *GravityChangeSwitch::s_name = "GravityChangeSwitch";

/* The direction passed to PlayStageEffect with the effect's position (0, 0, -1), copied from a
 * temporary as the original's start-up function does. */
static Vector3 s_effectDirection = Vector3(0.0f, 0.0f, -1.0f);

GravityChangeSwitch::GravityChangeSwitch(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_hitFlags(0) {
    m_name = s_name;
    m_effect.reset();
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_GRAVITY_CHANGE_SWITCH, CharInfo::CATEGORY_GADGET);
    CopyFromOwner(owner);

    m_target =
        Target::Create(boost::weak_ptr<CharInfo>(m_charInfo),
                       Target::Status::Homing | Target::Status::LookAt | Target::Status::GroupNone);

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "GRAVITYCHANGESWITCH.BIN");
    m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo));

    m_model->m_collisionCallback =
        ColliDetectCallback(boost::bind(&GravityChangeSwitch::OnCollision, this, _1));

    UpdateState();
}

GravityChangeSwitch::~GravityChangeSwitch() {
    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        if (effect) {
            effect->Deactivate();
        }

        m_effect.reset();
    }
}

void GravityChangeSwitch::Initialize() {
    CreateStageGravityState();
    RequestResource("GRAVITYCHANGESWITCH.BIN", REQUEST_BIN);
}

void GravityChangeSwitch::Finalize() {
    DestroyStageGravityState();
}

void GravityChangeSwitch::Create(SetAdapter *owner) {
    new GravityChangeSwitch(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void GravityChangeSwitch::UpdateBody(float dt) {
    m_model->Update(dt);

    if (m_hitFlags.Test(FLAG_TOUCHED)) {
        if (m_effect.expired()) {
            m_effect = PlayStageEffect(&m_charInfo->m_position, &s_effectDirection,
                                       STAGE_EFFECT_GRAVITY_HIT);
        }

        SetStageGravityDirection(m_params.gravity);
        AudioManager::Instance()->Play(SE_Z7059_CHANGEGRAVITY, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        Vibration::Start(5, Vibration::PAD_ALL);

        if (m_comId != 0) {
            SwitchManager::Instance()->SetState(m_comId, 1);
        }

        m_hitFlags.Reset(FLAG_TOUCHED);
    } else {
        UpdateState();
    }
}

void GravityChangeSwitch::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();

    /* Draws a debug line from the character info's position to the point 50 times the gravity
     * table's vector for the GRAVITY index away in the opposite direction. */

    Vector3 direction = *Gravity::Utility::GetVector(m_params.gravity);
    direction *= -50.0f;
    const Vector3 &end = m_charInfo->m_position + direction;

    Line segment(m_charInfo->m_position, end);

    DrawDebugLine(segment, 1.0f, ColorARGB(0xC0, 0xFF, 0xFF, 0));
}

void GravityChangeSwitch::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
    m_state = STATE_NONE;
}

void GravityChangeSwitch::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);
    m_model->SetMatrix(&matrix);
    m_target->SetPosition(m_charInfo->m_position);
}

void GravityChangeSwitch::UpdateState() {
    if (GetStageGravityDirection() == m_params.gravity) {
        if (m_state != STATE_DISABLED) {
            SetState(STATE_DISABLED);
        }
    } else {
        if (m_state != STATE_ENABLED) {
            SetState(STATE_ENABLED);
        }
    }
}

void GravityChangeSwitch::SetState(State state) {
    m_model->DeleteAllModels();

    switch (state) {
    case STATE_ENABLED:
        m_model->CreateModel(0, 0);
        UpdateModelMatrix();
        m_model->EnableCollisionCallbacks();
        m_target->SetFlags(Target::Status::Enabled);
        break;
    case STATE_DISABLED:
        m_model->CreateModel(1, 0);
        UpdateModelMatrix();
        m_model->DisableCollisionCallbacks();
        m_target->ClearFlags(Target::Status::Enabled);
        break;
    }

    m_state = state;
}

void GravityChangeSwitch::OnCollision(ColliDetectArgs &args) {
    if (IsTouchedByPlayerCharacter(args.m_hits)) {
        m_hitFlags.Set(FLAG_TOUCHED);
    }
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "GRAVITY", 0, 0, 5, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_gravityChangeSwitchGadgetTypeInfo = {
    "GravityChangeSwitch",
    GravityChangeSwitch::Initialize,
    GravityChangeSwitch::Finalize,
    GravityChangeSwitch::Create,
    0,
    0,
    0x14B4,
    1,
    0,
    10,
    s_paramInfo,
};
