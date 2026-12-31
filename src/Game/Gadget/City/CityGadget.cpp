/* The CITYGADGET gadget and its owner state (classes described in CityGadget.h). File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first).
 *
 * The damage callback is a boost::function object built with boost::bind(&CityGadget::OnDamage,
 * this, _1); its manager, invoker and copy functions come from the boost headers. */
#include "Game/Gadget/City/CityGadget.h"
#include "Game/Common/AttackKind.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Gadget/GadgetCollision.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Set/SetAdapter.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Gadget/GadgetData.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Math/NearZero.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

/* The five types that the "Type" parameter selects (name inferred). Types 0 and 1 share model id 0
 * and only type 1 has a broken model (2000); types 0 to 2 are damaged only by explosions, types 3
 * and 4 by every kind of attack but body blows, jumps, dashes, homing attacks and fire. */
static const CityGadgetType s_types[] = {
    {0, 1000, -1, SE_Z1053_BRKBLDG, ATTACK_KIND_EXPLOSION, 1.0f},
    {0, 1000, 2000, SE_Z1053_BRKBLDG, ATTACK_KIND_EXPLOSION, 1.0f},
    {1, 1001, -1, SE_Z1054_BRKGUNHUGE, ATTACK_KIND_EXPLOSION, 1.0f},
    {2, 1002, -1, SE_Z1056_BRKCITY01,
     ATTACK_KIND_CHAOS_BLAST | ATTACK_KIND_VEHICLE | ATTACK_KIND_BULLET | ATTACK_KIND_STICK |
         ATTACK_KIND_LASER | ATTACK_KIND_EXPLOSION | ATTACK_KIND_HOMING_BULLET,
     1.0f},
    {3, 1003, -1, SE_Z1058_BRKCITY03,
     ATTACK_KIND_CHAOS_BLAST | ATTACK_KIND_VEHICLE | ATTACK_KIND_BULLET | ATTACK_KIND_STICK |
         ATTACK_KIND_LASER | ATTACK_KIND_EXPLOSION | ATTACK_KIND_HOMING_BULLET,
     1.0f},
};

const char *CityGadget::s_name = "CityGadget";

CityGadget::CityGadget(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_type(0), m_data(0), m_health(0.0f) {
    m_name = s_name;

    if (owner->m_adapterState == 0) {
        owner->SetState(new CityGadgetState);
    }

    m_data = static_cast<CityGadgetState *>(owner->m_adapterState);
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_CITY_GADGET, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "CITYGADGET.BIN");
    SetupModel();
    UpdateModelMatrix();
    ApplyScale();
}

CityGadget::~CityGadget() {}

void CityGadget::Initialize() {
    RequestResource("CITYGADGET.BIN", REQUEST_BIN);
}

void CityGadget::Finalize() {}

void CityGadget::Create(SetAdapter *owner) {
    new CityGadget(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void CityGadget::UpdateBody(float dt) {
    switch (m_data->m_state) {
    case CityGadgetState::STATE_BREAKING: {
        EffectCrash3DRParams parameters(m_charInfo, 0);
        GadgetBuilder::ModelPartInfo *partInfo = m_model->GetPartInfo(m_type->effectEntry);
        parameters.clump = static_cast<RpClump *>(
            ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, partInfo->clumpFile));
        parameters.groundY = m_charInfo->m_position.y;
        parameters.speed = 1.0f;
        parameters.bounce = m_ownerFlag;
        parameters.playsEffects = 1;
        SetEffectCrash3D_R(&parameters);

        AudioManager::Instance()->Play(m_type->sound, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);

        if (m_type->brokenModelId == -1) {
            m_model->Hide();
            m_model->DisableAllCollisionSettings();
            m_owner->DeactivateAndKeepState();
            Finish();
        } else {
            m_model->DeleteAllModels();
            m_model->DisableAllCollisionSettings();
            m_model->CreateModel(m_type->brokenModelId, 0);
            m_model->EnableCollisionSetting(m_type->brokenModelId, m_charInfo);
            m_data->m_state = CityGadgetState::STATE_BROKEN;
            UpdateModelMatrix();
            ApplyScale();
        }
        break;
    }
    }

    m_model->Update(dt);
}

void CityGadget::ResetFromOwner(SetAdapter *owner) {
    CityGadgetParams previous = m_params;

    ReadOwner(owner);
    if (m_params.type != previous.type) {
        m_model->DeleteAllModels();
        m_model->DisableAllCollisionSettings();
        m_data->m_state = CityGadgetState::STATE_INTACT;
        SetupModel();
    }

    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();
}

void CityGadget::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));

    u32 ownerFlags;

    owner->GetInitialFlags(&ownerFlags);
    m_ownerFlag = (ownerFlags & SetAdapter::FLAG_TYPE_SPECIFIC) != 0;
    m_type = &s_types[m_params.type];
    m_health = m_type->health;
}

void CityGadget::SetupModel() {
    switch (m_data->m_state) {
    case CityGadgetState::STATE_INTACT: {
        m_model->CreateModel(m_type->modelId, 0);
        m_model->EnableCollisionSetting(m_type->modelId, m_charInfo);

        boost::shared_ptr<CharaColliAttack> attack(m_model->CreateAttack(m_type->modelId).lock());

        if (attack) {
            attack->SetDamageCallback(ATTACK_LEVEL_1,
                                      AttackCallback(boost::bind(&CityGadget::OnDamage, this, _1)));
        }
        break;
    }
    case CityGadgetState::STATE_BROKEN:
        m_model->CreateModel(m_type->brokenModelId, 0);
        m_model->EnableCollisionSetting(m_type->brokenModelId, m_charInfo);
        break;
    }
}

void CityGadget::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);

    Vector3 scale(m_params.scaleX, m_params.scaleY, m_params.scaleZ);

    matrix.Scale(scale);
    m_model->SetMatrix(&matrix);
}

void CityGadget::ApplyScale() {
    s32 modelId =
        m_data->m_state == CityGadgetState::STATE_INTACT ? m_type->modelId : m_type->brokenModelId;

    boost::shared_ptr<CharaColliBase> collision(m_model->GetCollision(modelId).lock());

    if (collision) {
        Vector3 scale(m_params.scaleX, m_params.scaleY, m_params.scaleZ);

        collision->Scale(&scale);
    }
}

void CityGadget::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;
    if (m_data->m_state == CityGadgetState::STATE_INTACT) {
        boost::shared_ptr<CharaColliAttack> attack(param.m_attacker.lock());

        if (attack && (m_type->attackMask & attack->m_kindFlags)) {
            param.m_result = ATTACK_RESULT_DAMAGED;
            m_health -= param.m_damage;
            param.field_0x40 = param.m_normal;
            if (m_health < 0.0f || IsNearZero(m_health)) {
                param.m_result = ATTACK_RESULT_DESTROYED;

                boost::shared_ptr<CharInfo> attacker = GetAttacker(param);
                if (attacker) {
                    AddScore(attacker, SCORE_STAGE_BREAK_OBJ);
                }
                m_data->m_state = CityGadgetState::STATE_BREAKING;
            }
        }
    }
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "Type", 0, 0, 4, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "ScaleX", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "ScaleY", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "ScaleZ", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_cityGadgetGadgetTypeInfo = {
    "CITYGADGET",
    CityGadget::Initialize,
    CityGadget::Finalize,
    CityGadget::Create,
    0,
    0,
    0xFA4,
    1,
    0,
    10,
    s_paramInfo,
};
