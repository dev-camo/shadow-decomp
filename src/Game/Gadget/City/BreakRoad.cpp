/* BreakRoad (class name from RTTI; the gadget's descriptor is "FALL_HIWAY"): a road section whose
 * model sets up one entry per road type. When the switch of its com id is on (SwitchManager), it
 * starts the motion of that entry, creates a particle control and plays SE_Z1084_STREETDOWN1. An
 * accepted attack starts the motion without the particle control and the sound. Half a second later
 * it calls the model's DisableAllCollisionSettings, and once the motion's work flag 3 is set it
 * finishes (behaviour inferred). File name inferred from the class. Method names marked "(name
 * inferred)" in the header are not original. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Gadget/City/BreakRoad.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

const char *BreakRoad::s_name = "BreakRoad";

BreakRoad::BreakRoad(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    /* Assumes the owner holds a valid 4-byte parameter block; otherwise SetAdapter::GetParams flags
     * the owner, skips the copy and m_roadType stays unset. */
    owner->GetParams(&m_roadType, sizeof(m_roadType));
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_BREAK_ROAD, CharInfo::CATEGORY_GADGET, "BreakRoad");
    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "BREAKROAD.BIN");

    m_modelType = m_roadType;
    m_model->CreateModel(m_modelType + 2, 0);
    m_model->EnableCollisionSetting(m_modelType, boost::weak_ptr<CharInfo>(m_charInfo));
    boost::weak_ptr<CharaColliAttack> attackWeak = m_model->CreateAttack(m_modelType);
    if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
        attack->SetDamageCallback(ATTACK_LEVEL_1,
                                  AttackCallback(boost::bind(&BreakRoad::OnDamage, this, _1)));
    }

    ReadOwner(m_owner);
    UpdateModelMatrix();
    m_state = STATE_WAIT;
    m_timer = 0.0f;
}

BreakRoad::~BreakRoad() {
    if (m_model) {
        delete m_model;
        m_model = 0;
    }
}

void BreakRoad::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_WAIT:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_model->DeleteAllModels();
            m_model->CreateModel(m_modelType, 0);
            m_model->SetupMotion(m_modelType);
            m_model->RequestMotion(m_modelType);
            m_state = STATE_START_BREAK;
        }
        break;

    case STATE_START_BREAK: {
        m_particleCtrl = CreateGadgetParticleCtrl();
        WeakGadgetParticleCtrl weakParticleCtrl;
        weakParticleCtrl.ptr = m_particleCtrl;
        m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        m_particleCtrl->Play(-1);
        m_state = STATE_BREAKING;
        AudioManager::Instance()->Play(SE_Z1084_STREETDOWN1, 0, 0);
        break;
    }

    case STATE_BREAKING:
        m_timer += dt;
        if (m_timer >= 0.5f) {
            m_model->DisableAllCollisionSettings();
            m_state = STATE_WAIT_MOTION_END;
        }
        break;

    case STATE_WAIT_MOTION_END: {
        boost::weak_ptr<_stMtnPlayWork> motion = m_model->GetMotionPlayWork(m_modelType);

        if (!motion.expired()) {
            /* The locked pointer is released before the call, as in the original. */
            _stMtnPlayWork *work = motion.lock().get();

            if (stMtnControlWorkFlag(work, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                Deactivate();
                Finish();
                return;
            }
        }
        break;
    }
    }

    UpdateModelMatrix();
}

void BreakRoad::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model) {
        m_model->UpdateMotion();

        /* A new road type sets the model up for it and writes the type back to the owner. */
        if (m_roadType != m_modelType) {
            m_model->DisableAllCollisionSettings();
            m_model->ReleaseAllMotions();
            m_model->DeleteAllModels();

            m_modelType = m_roadType;
            m_model->CreateModel(m_modelType + 2, 0);
            m_model->EnableCollisionSetting(m_modelType, boost::weak_ptr<CharInfo>(m_charInfo));
            boost::weak_ptr<CharaColliAttack> attackWeak = m_model->CreateAttack(m_modelType);
            if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
                attack->SetDamageCallback(
                    ATTACK_LEVEL_1, AttackCallback(boost::bind(&BreakRoad::OnDamage, this, _1)));
            }

            m_roadType = m_modelType;
            owner->SetParams(&m_roadType, sizeof(m_roadType));
        }

        m_model->DrawDebug();
    }
}

void BreakRoad::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    m_charInfo->m_rotation.x = m_charInfo->m_rotation.z = 0.0f;
    owner->GetParams(&m_roadType, sizeof(m_roadType));
    owner->GetComId(&m_comId);
}

void BreakRoad::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix(Matrix34::Translation(m_charInfo->m_position));
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
}

void BreakRoad::OnDamage(AttackCallbackParam &param) {
    /* Only a Chaos Blast, or a hit whose attack object is gone, breaks the road. */
    if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
        if ((attack->m_kindFlags & ATTACK_KIND_CHAOS_BLAST) == 0) {
            param.m_result = ATTACK_RESULT_BLOCKED;
            return;
        }
    }

    param.m_result = ATTACK_RESULT_DESTROYED;
    m_model->RequestMotion(m_modelType);
    m_state = STATE_BREAKING;
}

void BreakRoad::Initialize() {
    RequestResource("BREAKROAD.BIN", REQUEST_BIN);
}

void BreakRoad::Finalize() {}

void BreakRoad::Create(SetAdapter *owner) {
    new BreakRoad(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "Road Type", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_breakRoadGadgetTypeInfo = {
    "FALL_HIWAY", BreakRoad::Initialize, BreakRoad::Finalize, BreakRoad::Create, 0, 0, 0x89A, 1, 0,
    10,           s_paramInfo,
};
