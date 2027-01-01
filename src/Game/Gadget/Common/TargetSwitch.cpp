/* The TargetSwitch gadget (class described in TargetSwitch.h; the gadget's descriptor is
 * "TARGETSWITCH"). File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first).
 *
 * The damage callback is a boost::function object built with boost::bind(&TargetSwitch::OnDamage,
 * this, _1); its manager, invoker and copy functions come from the boost headers. */
#include "Game/Gadget/Common/TargetSwitch.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetCommonData.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include <cmath>

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

const char *TargetSwitch::s_name = "TargetSwitch";

TargetSwitch::TargetSwitch(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_CONTAINER, CharInfo::CATEGORY_GADGET);
    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, "TARGETSWITCH.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));

    boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(0);
    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->m_attackEnabled = false;
        attack->m_damageEnabled = true;
        attack->m_damageCallback = AttackCallback(boost::bind(&TargetSwitch::OnDamage, this, _1));
    }

    m_model->SetupMotion("mtn");
    m_model->EnableMotionYMove();
    m_target = Target::Create(Target::Status::Weapon);
    m_state = STATE_START;
    CopyFromOwner(m_owner);
    UpdateModelMatrix();
    SetColor(m_hitpoints);
}

TargetSwitch::~TargetSwitch() {}

void TargetSwitch::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_GO;
        break;

    case STATE_GO: {
        m_timer += dt;

        float angle = m_angleSpeed * m_timer;

        if (angle >= 180.0f) {
            m_state = STATE_WAIT;
            m_waitTimer = m_params.pause;
        }
        UpdatePosition(angle);
        break;
    }

    case STATE_RETURN: {
        m_timer += dt;

        float angle = m_angleSpeed * m_timer;

        if (m_timer > m_params.sec) {
            m_timer = 0.0f;
            m_state = STATE_WAIT;
            m_waitTimer = m_params.pause;
        }
        UpdatePosition(angle);
        break;
    }

    case STATE_WAIT:
        m_waitTimer -= dt;
        if (m_waitTimer <= 0.0f) {
            if (m_timer > 0.0f) {
                m_state = STATE_RETURN;
            } else {
                m_state = STATE_GO;
            }
        }
        break;

    case STATE_DESTROYED:
        if (m_owner) {
            u8 comId = 0;

            m_owner->GetComId(&comId);
            SwitchManager::Instance()->SetState(comId, 1);
            m_owner->Deactivate();
        }
        PlayCommonEffect(&m_charInfo->m_position, COMMON_EFFECT_OBJ_CRASH);
        Finish();
        break;
    }

    UpdateModelMatrix();
}

void TargetSwitch::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();

    if (m_model) {
        m_model->UpdateMotion();
        m_model->DrawDebug();

        Vector3 start = m_charInfo->m_position;

        Vector3 end(m_params.x, m_params.y, m_params.z);
        end += start;
        DrawDebugLine(Line(start, end), g_defaultDebugColor);
    }
}

void TargetSwitch::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_timer = 0.0f;
    m_angleSpeed = m_params.sec > 0.0f ? 360.0f / m_params.sec : 0.0f;
    m_hitpoints = m_params.hitpoint;
}

void TargetSwitch::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        m_model->SetMatrix(&matrix);
    }
    if (m_target) {
        m_target->SetPosition(m_charInfo->m_position);
    }
}

void TargetSwitch::UpdatePosition(float angle) {
    Vector3 start;
    /* The far end of the movement; computed here but not used (original behaviour). */
    Vector3 end(m_params.x, m_params.y, m_params.z);

    m_owner->GetPosition(&start);
    end += start;

    Vector3 offset(m_params.x, m_params.y, m_params.z);
    float halfLength = 0.5f * offset.Length();

    offset = offset.Normalized();

    offset *= halfLength - halfLength * std::cos(ToRadians(angle));

    m_charInfo->m_position = offset + start;
}

void TargetSwitch::OnDamage(AttackCallbackParam &param) {
    if (m_state != STATE_DESTROYED) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if (attack->m_kindFlags & ATTACK_KIND_JUMP) {
                param.m_result = ATTACK_RESULT_BLOCKED;
                return;
            }
        }

        m_hitpoints -= param.m_damage;
        if (m_hitpoints <= 0.0f) {
            param.m_result = ATTACK_RESULT_DESTROYED;
            m_state = STATE_DESTROYED;
            AudioManager::Instance()->Play(SE_CN15_TARGETTURN, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        } else {
            param.m_result = ATTACK_RESULT_DAMAGED;
            AudioManager::Instance()->Play(SE_CN14_TARGETSW, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }

        if (m_model) {
            m_model->RequestMotion(0);
        }
        SetColor(m_hitpoints);
    } else {
        param.m_result = ATTACK_RESULT_BLOCKED;
    }
}

void TargetSwitch::SetColor(float hitpoints) {
    if (m_model) {
        m_model->DisableAllMaterialSettings();

        if (hitpoints >= 8.0f) {
            m_model->EnableMaterialSetting("purple");
        } else if (hitpoints >= 6.0f) {
            m_model->EnableMaterialSetting("blue");
        } else if (hitpoints >= 4.0f) {
            m_model->EnableMaterialSetting("green");
        } else if (hitpoints >= 2.0f) {
            m_model->EnableMaterialSetting("yellow");
        } else {
            m_model->EnableMaterialSetting("red");
        }
    }
}

void TargetSwitch::Initialize() {
    RequestResource("TARGETSWITCH.BIN", REQUEST_BIN);
}

void TargetSwitch::Finalize() {}

void TargetSwitch::Create(SetAdapter *owner) {
    new TargetSwitch(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "sec", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "pause", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "hitpoint", 2, 2, 10, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_targetSwitchGadgetTypeInfo = {
    "TARGETSWITCH",
    TargetSwitch::Initialize,
    TargetSwitch::Finalize,
    TargetSwitch::Create,
    0,
    0,
    0x16,
    1,
    0,
    10,
    s_paramInfo,
};
