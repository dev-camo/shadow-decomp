/* The ArkLaser gadget (class described in Game/ArkLaser.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The callbacks it hands to the probe's attack object are boost::function objects built with
 * boost::bind(&ArkLaser::method, this, _1); their manager, invoker and copy functions come from
 * the boost headers. */
/* The RTTI data of TNumEdit.h comes before that of CharaColliBaseCharInfo.h at the start of the
 * unit's .data, .sdata and .rodata, so TNumEdit.h is included before CharaColliBaseCharInfo.h.
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit that RTTI
 * data; revisit when the original inline functions or their real callers are recovered. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/ArkLaser.h"
#include "Game/AngleConversion.h"
#include "Game/CharInfo.h"
#include "Game/GadgetStageData.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"
#include "Game/CharaColliManager.h"
#include "Game/MotionControl.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Effect::System::EffectElement;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The beam length at which the model is not scaled: MakeBeamMatrix scales the model along y by the
 * length divided by this (name inferred). */
static const float s_modelLength = MetersToUnits(10.0f);
/* The radius of the probe (name inferred). */
static const float s_radius = MetersToUnits(5.0f);
/* The direction that effect 0x27 is created with (name inferred). It is copy-constructed from a
 * temporary, as in the original (the call of the copy constructor at USA 0x8026EE80). */
static Vector3 s_effectDirection = Vector3(0.0f, 0.0f, -1.0f);
/* What OnHitBefore stores in the callback parameter's m_speed, where the bullets store their speed
 * (name inferred). */
static const float s_callbackSpeed = MetersToUnits(10.0f);

/* Builds the matrix of the beam (name inferred): the identity moved to position, turned about y,
 * x and z by rotation and scaled along y by length / s_modelLength. The matrix is written through
 * the pointer (spelling inferred): returning a local matrix by value compiles to a copy that the
 * original function (USA 0x8026ECC4, 0x9C bytes) does not have (0xAC bytes, measured). */
static void MakeBeamMatrix(Matrix34 *matrix, const Vector3 *position, const Angle3 *rotation,
                           float length) {
    *matrix = g_identityMatrix;
    matrix->Translate(*position);
    matrix->RotateY(rotation->y);
    matrix->RotateX(rotation->x);
    matrix->RotateZ(rotation->z);
    matrix->Scale(1.0f, length / s_modelLength, 1.0f);
}

const char *ArkLaser::s_name = "ArkLaser";

ArkLaser::ArkLaser(Task *parent, SetAdapter *owner) : Gadget(parent, owner), m_state(STATE_INIT) {
    m_name = s_name;
    m_effect.reset();

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ARK_LASER, CharInfo::CATEGORY_GADGET);
    CopyFromOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "ARKLASER.BIN");

    Angle3 rotation(ToRadians(90.0f), 0.0f, 0.0f);

    m_probe = CharaColliManagerSingleton::Instance()->CreateCylinder(
        m_charInfo, 0.5f * m_params.length, s_radius, 0x140000, CULLING_GROUP_GADGET, 0,
        g_zeroVector, rotation, ROTATE_ORDER_XYZ);

    {
        boost::shared_ptr<CharaColliAttack> attack =
            CharaColliManagerSingleton::Instance()->CreateAttack(m_probe).lock();

        attack->SetAttack(ATTACK_LEVEL_4, 1.0f, ATTACK_KIND_LASER,
                          AttackCallback(boost::bind(&ArkLaser::OnHitBefore, this, _1)),
                          AttackCallback(boost::bind(&ArkLaser::OnHitAfter, this, _1)));
        attack->m_attackEnabled = false;
        m_probe->UnkSlot2(-1);
    }

    SetState(STATE_CHARGE);
}

ArkLaser::~ArkLaser() {
    if (!m_effect.expired()) {
        boost::shared_ptr<EffectElement> effect = m_effect.lock();

        if (effect) {
            effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
        }
        m_effect.reset();
    }
    m_sound.Stop();
}

/* The descriptor's load hook: adds the model file to the list of resources to load (behaviour
 * inferred). */
void ArkLaser::Initialize() {
    RequestResource("ARKLASER.BIN", REQUEST_BIN);
}

void ArkLaser::Finalize() {}

void ArkLaser::Create(SetAdapter *owner) {
    new ArkLaser(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void ArkLaser::UpdateBody(float dt) {
    switch (m_state) {
    case STATE_CHARGE:
        m_timer += dt;
        if (m_timer >= 1.0f) {
            SetState(STATE_OPEN);
        }
        break;
    case STATE_OPEN:
        if (stMtnControlWorkFlag(m_model->GetMotionPlayWork(0).lock().get(), 0, 3,
                                 ST_MTN_FLAG_CTRL_READ)) {
            SetState(STATE_SHOT);
        }
        break;
    case STATE_SHOT:
        m_timer += dt;
        if (m_timer >= m_params.shotSeconds) {
            SetState(STATE_CLOSE);
        }
        break;
    case STATE_CLOSE:
        if (stMtnControlWorkFlag(m_model->GetMotionPlayWork(0).lock().get(), 0, 3,
                                 ST_MTN_FLAG_CTRL_READ)) {
            SetState(STATE_WAIT);
        }
        break;
    case STATE_WAIT:
        m_timer += dt;
        if (m_timer >= m_params.waitSeconds) {
            SetState(STATE_CHARGE);
        }
        break;
    case STATE_RESET:
        SetState(STATE_CHARGE);
        break;
    }

    m_model->Update(dt);
}

void ArkLaser::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    SetState(STATE_RESET);
    UpdateModelMatrix();
    m_probe->SetSize(s_radius, -2, 0.0f, 0.5f * m_params.length);
    m_model->UpdateMotion();
    m_probe->DrawDebug();
}

void ArkLaser::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
}

void ArkLaser::UpdateModelMatrix() {
    Matrix34 matrix;

    MakeBeamMatrix(&matrix, &m_charInfo->m_position, &m_charInfo->m_rotation, m_params.length);
    m_model->SetMatrix(&matrix);
}

void ArkLaser::SetState(State state) {
    switch (m_state) {
    case STATE_SHOT: {
        boost::shared_ptr<CharaColliAttack> attack =
            CharaColliManagerSingleton::Instance()->GetAttack(m_probe).lock();

        attack->m_attackEnabled = false;
        m_probe->UnkSlot2(-1);
        m_sound.Stop();
        break;
    }
    }

    switch (state) {
    case STATE_CHARGE:
        m_timer = 0.0f;
        AudioManager::Instance()->Play(SE_Z7055_ENERGYBEAM1, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        break;
    case STATE_WAIT:
        m_timer = 0.0f;
        break;
    case STATE_SHOT: {
        boost::shared_ptr<CharaColliAttack> attack =
            CharaColliManagerSingleton::Instance()->GetAttack(m_probe).lock();

        attack->m_attackEnabled = true;
        m_probe->UnkSlot1(-1);
        m_sound = PlayLoopAt(SE_Z7056_ENERGYBEAM2_LP, &m_charInfo->m_position, this);
        break;
    }
    }

    OnStateChange(m_state, state);
    m_state = state;
}

void ArkLaser::OnStateChange(State previous, State next) {
    switch (previous) {
    case STATE_CHARGE: {
        boost::shared_ptr<EffectElement> effect = m_effect.lock();

        if (effect) {
            effect->RequestStop();
        }
        m_effect.reset();
        break;
    }
    case STATE_CLOSE:
        m_model->ReleaseAllMotions();
        m_model->DeleteAllModels();
        break;
    }

    switch (next) {
    case STATE_CHARGE:
        if (m_effect.expired()) {
            m_effect = PlayStageEffect(&m_charInfo->m_position, &s_effectDirection, 0x27);

            boost::shared_ptr<EffectElement> effect = m_effect.lock();

            if (effect) {
                Matrix34 matrix;

                MakeBeamMatrix(&matrix, &m_charInfo->m_position, &m_charInfo->m_rotation,
                               m_params.length);
                effect->SetBaseMatrix(matrix);
            }
        }
        break;
    case STATE_OPEN:
        m_model->CreateModel(0, 0);
        m_model->SetupMotion(0);
        m_model->RequestMotion(0, 1);
        UpdateModelMatrix();
        break;
    case STATE_CLOSE:
        m_model->RequestMotion(0, 2);
        break;
    case STATE_RESET:
        m_model->ReleaseAllMotions();
        m_model->DeleteAllModels();
        break;
    }
}

void ArkLaser::OnHitBefore(AttackCallbackParam &param) {
    Vector3 halfAxis(0.0f, 0.5f * m_params.length, 0.0f);
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);
    halfAxis = matrix * halfAxis;

    Line axis(m_charInfo->m_position + halfAxis, m_charInfo->m_position - halfAxis);
    Vector3 nearest(GetClosestPointOnSegment(&axis, &param.m_point));

    param.m_direction = param.m_point - nearest;
    param.m_direction.Normalize();
    param.m_speed = s_callbackSpeed;
    param.m_damage = 1.0f;
}

void ArkLaser::OnHitAfter(AttackCallbackParam &param) {}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "Length point", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "ShotSec", 0, 0, 0, 2.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "WaitSec", 0, 0, 0, 6.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_arkLaserGadgetTypeInfo = {
    "ArkLaser", ArkLaser::Initialize, ArkLaser::Finalize, ArkLaser::Create, 0, 0, 0x14BE, 1, 0,
    10,         s_paramInfo,
};
