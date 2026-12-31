/* SpaceGadget (class name from RTTI): a gadget that shows the model SPACEGADGET.BIN with the part
 * given by the parameter Model and turns it at the speeds RotDegSpdX, RotDegSpdY and RotDegSpdZ.
 * When the model has the entry Model + 1000, the part's attack object calls OnDamage; once the
 * health is used up, the gadget plays SE_Z7076_BREAK1, breaks the clump named by that entry into
 * pieces (SetEffectCrash3D_R) and marks itself finished (behaviour inferred). File name inferred
 * from the class. Method names marked "(name inferred)" are not original. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Gadget/Ark/SpaceGadget.h"
#include "Game/Gadget/GadgetCollision.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Gadget/GadgetData.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Math/NearZero.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "boost/bind.hpp"

using SonicteamUSA::System::CharaColli::CharaColliAttack;

const char *SpaceGadget::s_name = "SpaceGadget";

SpaceGadget::SpaceGadget(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_state(STATE_INTACT) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_SPACE_GADGET, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "SPACEGADGET.BIN");
    SetupModel();
}

SpaceGadget::~SpaceGadget() {}

void SpaceGadget::Initialize() {
    RequestResource("SPACEGADGET.BIN", REQUEST_BIN);
}

void SpaceGadget::Finalize() {}

void SpaceGadget::Create(SetAdapter *owner) {
    new SpaceGadget(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void SpaceGadget::UpdateBody(float dt) {
    switch (m_state) {
    case STATE_INTACT:
        m_charInfo->m_rotation.x += m_params.rotSpdX * dt;
        m_charInfo->m_rotation.y += m_params.rotSpdY * dt;
        m_charInfo->m_rotation.z += m_params.rotSpdZ * dt;
        UpdateModelMatrix();
        break;
    case STATE_BREAKING: {
        m_model->Hide();
        m_model->DisableAllCollisionSettings();
        AudioManager::Instance()->Play(SE_Z7076_BREAK1, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);

        EffectCrash3DRParams parameters(m_charInfo, 0);
        GadgetBuilder::ModelPartInfo *partInfo = m_model->GetPartInfo(m_params.model + 1000);
        ResourceManager *resources = ResourceManager::Instance();
        parameters.clump =
            static_cast<RpClump *>(resources->GetData(RESOURCE_STAGE_GADGET, partInfo->clumpFile));
        parameters.groundY = m_charInfo->m_position.y;
        parameters.speed = 1.0f;
        parameters.bounce = 0;
        parameters.playsEffects = 1;
        SetEffectCrash3D_R(&parameters);

        m_owner->DeactivateUntilOutOfRange();
        Finish();
        break;
    }
    }
    m_model->Update(dt);
}

void SpaceGadget::ResetFromOwner(SetAdapter *owner) {
    SpaceGadgetParams previous = m_params;

    ReadOwner(owner);
    if (m_params.model != previous.model) {
        if (m_model->HasModel(m_params.model)) {
            m_model->DeleteAllModels();
            m_model->DisableAllCollisionSettings();
            SetupModel();
        } else {
            m_params.model = previous.model;
            /* ReadOwner has already converted the speeds to radians, so they are written back
             * in radians (original behaviour). */
            owner->SetParams(&m_params, sizeof(m_params));
        }
    }
    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();
}

void SpaceGadget::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_params.rotSpdX *= g_pi / 180.0f;
    m_params.rotSpdY *= g_pi / 180.0f;
    m_params.rotSpdZ *= g_pi / 180.0f;
    m_health = 1.0f;
    m_state = STATE_INTACT;
}

void SpaceGadget::SetupModel() {
    m_model->CreateModel(m_params.model, 0);
    m_model->EnableCollisionSetting(m_params.model, m_charInfo);
    if (m_model->GetPartInfo(m_params.model + 1000)) {
        boost::shared_ptr<CharaColliAttack> attack(m_model->CreateAttack(m_params.model).lock());

        if (attack) {
            attack->SetDamageCallback(
                ATTACK_LEVEL_1, AttackCallback(boost::bind(&SpaceGadget::OnDamage, this, _1)));
        }
    }
}

void SpaceGadget::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);
    m_model->SetMatrix(&matrix);
}

void SpaceGadget::OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DAMAGED;

    if (m_state != STATE_BREAKING) {
        m_health -= param.m_damage;

        if (m_health < 0.0f || IsNearZero(m_health)) {
            param.m_result = ATTACK_RESULT_DESTROYED;

            boost::shared_ptr<CharInfo> attacker(GetAttacker(param));

            if (attacker) {
                AddScore(attacker, SCORE_STAGE_BREAK_OBJ);
            }

            m_state = STATE_BREAKING;
        }
    }
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "Model", 0, 0, 100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "RotDegSpdX", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "RotDegSpdY", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "RotDegSpdZ", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_spaceGadgetGadgetTypeInfo = {
    "SPACEGADGET",
    SpaceGadget::Initialize,
    SpaceGadget::Finalize,
    SpaceGadget::Create,
    0,
    0,
    0x1392,
    1,
    0,
    10,
    s_paramInfo,
};
