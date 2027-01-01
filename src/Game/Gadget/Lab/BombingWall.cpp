/* BombingWall (class name from RTTI; the gadget's descriptor is "BombingWall"). File name inferred
 * from the class. Method names marked "(name inferred)" in the header are not original.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Gadget/Lab/BombingWall.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetCollision.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The ids of the model entries whose files the break effect shows, by type (name inferred). */
static const int s_breakEntries[BombingWall::TYPE_COUNT] = {1000, 1001};

const char *BombingWall::s_name = "BombingWall";

BombingWall::BombingWall(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_state(STATE_INTACT) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_BOMBING_WALL, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "BOMBINGWALL.BIN");
    m_target = Target::Create(boost::weak_ptr<CharInfo>(m_charInfo),
                              Target::Status::LookAt | Target::Status::GroupNone);
    SetupModel();
    UpdateModelMatrix();
}

BombingWall::~BombingWall() {}

void BombingWall::Initialize() {
    RequestResource("BOMBINGWALL.BIN", REQUEST_BIN);
}

void BombingWall::Finalize() {}

void BombingWall::Create(SetAdapter *owner) {
    new BombingWall(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void BombingWall::UpdateBody(float dt) {
    switch (m_state) {
    case STATE_BREAK_BY_TRIGGER:
    case STATE_BREAK_BY_ATTACK: {
        EffectCrash3DRParams effect(m_charInfo, 0);

        effect.clump = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
            RESOURCE_STAGE_GADGET, m_model->GetPartInfo(s_breakEntries[m_params.type])->clumpFile));
        effect.groundY = m_charInfo->m_position.y;
        effect.speed = 1.5f;
        effect.bounce = 0;
        effect.playsEffects = 1;
        SetEffectCrash3D_R(&effect);

        AudioManager::Instance()->Play(SE_Z6074_BRKWALL, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        m_model->Hide();
        m_model->DisableAllCollisionSettings();

        if (m_comId >= 1) {
            SwitchManager::Instance()->SetStateAndKeep(m_comId, 1);
        }

        m_owner->DeactivateAndKeepState();
        Finish();
        break;
    }

    case STATE_INTACT:
        if (m_comId >= 1 && SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_state = STATE_BREAK_BY_TRIGGER;
            break;
        }

        if (m_params.type == TYPE_OUT) {
            boost::shared_ptr<CharInfo> nearest =
                PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position).lock();

            if (nearest) {
                Vector3 distance = nearest->m_position - m_charInfo->m_position;

                if (distance.Length() < m_params.range) {
                    m_state = STATE_BREAK_BY_TRIGGER;
                    break;
                }
            }
        }
        break;
    }

    m_model->Update(dt);
}

void BombingWall::ResetFromOwner(SetAdapter *owner) {
    BombingWallParams previous = m_params;

    ReadOwner(owner);

    if (m_params.type != previous.type) {
        m_model->DeleteAllModels();
        m_model->DisableAllCollisionSettings();
        m_state = STATE_INTACT;
        SetupModel();
    }

    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();
    DrawDebugSphere(m_charInfo->m_position, m_params.range, g_defaultDebugColor);
}

void BombingWall::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
    owner->GetParams(&m_params, sizeof(m_params));
}

void BombingWall::SetupModel() {
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo));

    boost::shared_ptr<CharaColliAttack> attack = m_model->CreateAttack(0).lock();

    if (attack) {
        attack->SetDamageCallback(ATTACK_LEVEL_1,
                                  AttackCallback(boost::bind(&BombingWall::OnDamage, this, _1)));
    }
}

void BombingWall::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);
    m_model->SetMatrix(&matrix);
    m_target->SetPosition(m_charInfo->m_position);
}

void BombingWall::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;

    if (m_state == STATE_INTACT) {
        boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock();

        if (attack && (attack->m_kindFlags & ATTACK_KIND_EXPLOSION)) {
            param.m_result = ATTACK_RESULT_DESTROYED;

            boost::shared_ptr<CharInfo> attacker = GetAttacker(param);

            if (attacker) {
                AddScore(attacker, SCORE_STAGE_BREAK_OBJ_HARD);
            }

            m_state = STATE_BREAK_BY_ATTACK;
        }
    }
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "Type 0:Out 1:In", BombingWall::TYPE_OUT, BombingWall::TYPE_OUT,
     BombingWall::TYPE_IN, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "Range (point)", 0, 0, 0, 50.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_bombingWallGadgetTypeInfo = {
    "BombingWall",
    BombingWall::Initialize,
    BombingWall::Finalize,
    BombingWall::Create,
    0,
    0,
    0x1004,
    1,
    0,
    10,
    s_paramInfo,
};
