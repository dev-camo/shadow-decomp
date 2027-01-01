/* ElecRollHexa (class name from RTTI); original filename unknown. */
#include "Game/Gadget/Cyber/ElecRollHexa.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/SharedConstants.h"
#include "Game/GameState/GameState.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Gadget/GadgetBuilder.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Common/TaskManager.h"
#include "boost/bind.hpp"
#include <cmath>

using SonicteamUSA::System::CharaColli::CharaColliAttack;

const char *ElecRollHexa::s_name = "ElecRollHexa";

ElecRollHexa::ElecRollHexa(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_rotateSpeed, 4);
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_ELEC_CIRCUIT, CharInfo::CATEGORY_GADGET, "ElecRollHexa");
    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "ROLLHEXA.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col", m_charInfo);
    boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(0);
    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->SetDamageCallback(ATTACK_LEVEL_1,
                                  AttackCallback(boost::bind(&ElecRollHexa::OnDamage, this, _1)));
    }
    CopyFromOwner(m_owner);
    //! @bug The first transform reads m_heightOffset at USA (GUPE8P) 0x80267378 before
    //! UpdateMotion has set it.
    /* Matching workaround: zeroing the offset adds two instructions to the constructor.
     * Start at the owner's height in portable builds. Revisit if an earlier write is found. */
#ifndef SHADOW_MATCHING
    m_heightOffset = 0.0f;
#endif
    UpdateModelMatrix();
    m_state = STATE_IDLE;
    m_timer = 0.0f;
}

ElecRollHexa::~ElecRollHexa() {
    if (m_model) {
        delete m_model;
        m_model = 0;
    }
}

void ElecRollHexa::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }
    switch (m_state) {
    case STATE_IDLE:
        UpdateMotion();
        break;
    case STATE_BREAKING:
        ShowBreakEffect();
        Deactivate();
        Finish();
        return;
    }
    UpdateModelMatrix();
}

void ElecRollHexa::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateMotion();
    UpdateModelMatrix();
    if (m_model) {
        m_model->UpdateMotion();
        m_model->DrawDebug();
    }
}

void ElecRollHexa::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_rotateSpeed, 4);
}

void ElecRollHexa::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix(Matrix34::Translation(Vector3(m_charInfo->m_position.x,
                                                      m_heightOffset + m_charInfo->m_position.y,
                                                      m_charInfo->m_position.z)));
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
}

void ElecRollHexa::UpdateMotion() {
    m_timer += g_gameState.frameTime.playFrameTime;
    m_charInfo->m_rotation.y = m_timer * (m_rotateSpeed * (g_pi / 180.0f));
    const float phase = (m_timer - static_cast<int>(m_timer / 5.0f) * 5.0f) / 5.0f;
    m_heightOffset = 2.5f * std::sin((2.0f * g_pi) * phase);
}

void ElecRollHexa::OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DESTROYED;
    m_state = STATE_BREAKING;
}

void ElecRollHexa::ShowBreakEffect() {
    AudioManager::Instance()->Play(SE_Z2065_CWALL_BREAK, 0, 0);
    if (m_model) {
        GadgetBuilder::ModelPartInfo *partInfo = m_model->GetPartInfo(1);
        if (partInfo) {
            ResourceManager *resources = ResourceManager::Instance();
            EffectCrash3DRParams parameters(m_charInfo, 0);
            parameters.speed = 1.5f;
            parameters.clump = static_cast<RpClump *>(
                resources->GetData(RESOURCE_STAGE_GADGET, partInfo->clumpFile));
            parameters.playsEffects = 1;
            parameters.time = 150;
            SetEffectCrash3D_R(&parameters);
        }
    }
}

void ElecRollHexa::Initialize() {
    RequestResource("ROLLHEXA.BIN", REQUEST_BIN);
}

void ElecRollHexa::Finalize() {}

void ElecRollHexa::Create(SetAdapter *owner) {
    new ElecRollHexa(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "RotateSpeed", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_elecRollHexaGadgetTypeInfo = {
    "ELEC_ROLLHEXA",
    ElecRollHexa::Initialize,
    ElecRollHexa::Finalize,
    ElecRollHexa::Create,
    0,
    0,
    0x7E8,
    1,
    0,
    10,
    s_paramInfo,
};
