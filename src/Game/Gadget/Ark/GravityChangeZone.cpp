/* The GravityChangeZone gadget (behaviour in the class comment). File name inferred from the
 * class. Method names marked "(name inferred)" are not original.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The zone model's collision callback is a boost::function object built with
 * boost::bind(&GravityChangeZone::OnCollision, this, _1); its manager, invoker and copy functions
 * come from the boost headers. */
#include "Game/Gadget/Ark/GravityChangeZone.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetCollision.h"
#include "Game/Gadget/GadgetStageData.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Stage/StageEffectId.h"
#include "Game/Common/Gravity.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::CharaColliBase;

/* The effect direction (0, 0, -1). The startup function copies it from a temporary. */
static const Vector3 s_effectDirection = Vector3(0.0f, 0.0f, -1.0f);

const char *GravityChangeZone::s_name = "GravityChangeZone";

/* The owner must be live and its GRAVITY index must be in 0..5. Construction assumes the character
 * info, both models and the particle control are created successfully. The zone model's callback
 * borrows this object, so it must not run after destruction. */
GravityChangeZone::GravityChangeZone(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_hitFlags(0) {
    m_name = s_name;
    m_effect.reset();
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_GRAVITY_CHANGE_ZONE, CharInfo::CATEGORY_GADGET);
    CopyFromOwner(owner);

    m_switchModel = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "GRAVITYCHANGESWITCH.BIN");
    m_zoneModel = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "GRAVITYCHANGEZONE.BIN");
    m_zoneModel->CreateModel(0, 0);
    m_zoneModel->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo));

    m_zoneModel->m_collisionCallback =
        ColliDetectCallback(boost::bind(&GravityChangeZone::OnCollision, this, _1));

    {
        boost::shared_ptr<CharaColliBase> colli(m_zoneModel->GetCollision(0).lock());

        if (colli) {
            colli->SetRangeFlags(0x140100, -1);
        }
    }

    UpdateState();

    m_particleCtrl = CreateGadgetParticleCtrl();

    WeakGadgetParticleCtrl weakParticleCtrl;
    weakParticleCtrl.ptr = m_particleCtrl;
    m_zoneModel->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
    m_particleCtrl->PlayExternal(-1);
}

GravityChangeZone::~GravityChangeZone() {
    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        if (effect) {
            effect->Deactivate();
        }

        m_effect.reset();
    }
}

void GravityChangeZone::Initialize() {
    CreateStageGravityState();
    RequestResource("GRAVITYCHANGESWITCH.BIN", REQUEST_BIN);
    RequestResource("GRAVITYCHANGEZONE.BIN", REQUEST_BIN);
}

void GravityChangeZone::Finalize() {
    DestroyStageGravityState();
}

void GravityChangeZone::Create(SetAdapter *owner) {
    new GravityChangeZone(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void GravityChangeZone::UpdateBody(float dt) {
    m_switchModel->Update(dt);
    m_zoneModel->Update(dt);
    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }

    if (m_hitFlags.Test(FLAG_TOUCHED)) {
        if (m_effect.expired()) {
            m_effect = PlayStageEffect(m_charInfo->m_position, s_effectDirection,
                                       STAGE_EFFECT_GRAVITY_HIT);
        }

        SetStageGravityDirection(m_params.gravity);
        Vibration::Start(5, Vibration::PAD_ALL);

        if (m_comId != 0) {
            SwitchManager::Instance()->SetState(m_comId, 1);
        }

        AudioManager::Instance()->Play(SE_Z7059_CHANGEGRAVITY, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        m_hitFlags.Reset(FLAG_TOUCHED);
    } else {
        UpdateState();
    }
}

void GravityChangeZone::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();
    m_switchModel->UpdateMotion();
    m_zoneModel->UpdateMotion();
    m_zoneModel->DrawDebug();

    /* Draws a debug line 50 units against the selected gravity direction. The index
     * from the owner is used without a bounds check. */
    Vector3 direction = *Gravity::Utility::GetVector(m_params.gravity);
    direction *= -50.0f;
    Line segment(m_charInfo->m_position, m_charInfo->m_position + direction);

    DrawDebugLine(segment, 1.0f, ColorARGB(0xC0, 0xFF, 0xFF, 0));
}

void GravityChangeZone::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
    m_state = STATE_NONE;
}

void GravityChangeZone::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);
    m_switchModel->SetMatrix(&matrix);
    m_zoneModel->SetMatrix(&matrix);
}

void GravityChangeZone::UpdateState() {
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

void GravityChangeZone::SetState(State state) {
    m_switchModel->DeleteAllModels();

    switch (state) {
    case STATE_ENABLED:
        m_switchModel->CreateModel(0, 0);
        UpdateModelMatrix();
        m_zoneModel->EnableCollisionCallbacks();
        break;
    case STATE_DISABLED:
        m_switchModel->CreateModel(1, 0);
        UpdateModelMatrix();
        m_zoneModel->DisableCollisionCallbacks();
        break;
    }

    m_state = state;
}

void GravityChangeZone::OnCollision(ColliDetectArgs &args) {
    if (IsTouchedByPlayerCharacter(args.m_hits)) {
        m_hitFlags.Set(FLAG_TOUCHED);
    }
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "GRAVITY", 0, 0, 5, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_gravityChangeZoneGadgetTypeInfo = {
    "GravityChangeZone",
    GravityChangeZone::Initialize,
    GravityChangeZone::Finalize,
    GravityChangeZone::Create,
    0,
    0,
    0x14B5,
    1,
    0,
    10,
    s_paramInfo,
};
