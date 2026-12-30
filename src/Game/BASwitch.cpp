/* BASwitch::BASwitch (class name from RTTI; the gadget's descriptor is "BA Switch") and the table
 * of switch records that it keeps (behaviour in Game/BASwitch.h). File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first).
 *
 * The command handler and the base model attack object's callback are boost::function objects built
 * with boost::bind(&BASwitch::OnCommand, this, _1) and boost::bind(&BASwitch::OnDamage, this, _1);
 * their managers, invokers and copy functions come from the boost headers. */
#include "Game/BASwitch.h"
#include "Game/CharCommand.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GadgetUtility.h"
#include "Game/MetersToUnits.h"
#include "Game/MissionManager.h"
#include "Game/SwitchManager.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

static const char *s_modelFile = "BASWITCH.BIN";

/* The heights of m_target and m_missionTarget above the character info (names inferred). */
static const float s_targetHeight = MetersToUnits(1.0f);
static const float s_missionTargetHeight = MetersToUnits(5.0f);

/* The table of switch records (name inferred). */
static BASwitch::SwitchRecord s_switchRecords[4];

namespace BASwitch {

const char *BASwitch::s_name = "BASwitch";

BASwitch::BASwitch(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_BA_SWITCH, CharInfo::CATEGORY_GADGET);
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&BASwitch::OnCommand, this, _1));
    CopyFromOwner(owner);
    SetupModels();

    m_missionTarget =
        GiMissionTarget::Create(Mission::Type::Dark, GiMissionTarget::ORIENTATION_UPRIGHT);
    m_missionTarget->SetVisible(true);
    m_target = Target::Create(boost::weak_ptr<CharInfo>(m_charInfo), Target::Status::Vacuum);

    if (IsSwitchRecordOn(m_comId)) {
        SwitchManager::Instance()->SetState(m_comId, 1);
        m_models[0]->RequestMotionAtEnd(0, MOTION_ON);
        ShowState(DISPLAY_ON);
    } else {
        SwitchManager::Instance()->SetState(m_comId, 0);
        m_models[0]->RequestMotionAtEnd(0, MOTION_OFF);
        ShowState(DISPLAY_OFF);
    }

    UpdateModelMatrix();
}

BASwitch::~BASwitch() {
    Target::Release(m_target);
}

void BASwitch::UpdateBody(float dt) {
    if (m_flags.Test(FLAG_PENDING_ON_SOUND) && m_models[0]->IsMotionEnd(0)) {
        AudioManager::Instance()->Play(SE_Z9058_BASWITCH2, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        m_flags.Reset(FLAG_PENDING_ON_SOUND);
    }

    for (int i = 0; i < 3; i++) {
        if (m_models[i].get() != 0) {
            m_models[i]->Update(dt);
        }
    }
    for (int i = 0; i < 3; i++) {
        if (m_particleCtrls[i].get() != 0) {
            m_particleCtrls[i]->Update(dt);
        }
    }

    m_recoveryTime -= dt;
    if (m_recoveryTime <= 0.0f) {
        m_recoveryTime = 0.0f;
        m_flags.Reset(FLAG_RECOVERING);
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_RUN;
        break;
    case STATE_RUN:
    case STATE_END:
        /* STATE_RUN, set above, has nothing more to do; nothing in this file stores STATE_END, but
         * the original's dispatch tests for it. */
        break;
    }

    UpdateModelMatrix();
}

void BASwitch::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();
}

void BASwitch::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
    m_state = STATE_START;
    m_recoveryTime = 0.0f;
    m_flags.Clear();
}

void BASwitch::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);

    for (int i = 0; i < 3; i++) {
        if (m_models[i].get() != 0) {
            m_models[i]->SetMatrix(&matrix);
        }
    }

    if (m_missionTarget.get() != 0) {
        Vector3 position = m_charInfo->m_position;
        position.y += s_missionTargetHeight;
        m_missionTarget->SetPosition(position);
    }

    if (m_target.get() != 0) {
        Vector3 position = m_charInfo->m_position;
        position.y += s_targetHeight;
        m_target->SetPosition(position);
    }
}

void BASwitch::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;
    if (m_recoveryTime > 0.0f) {
        return;
    }
    if (m_state != STATE_RUN) {
        return;
    }

    if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
        if ((attack->m_kindFlags &
             (ATTACK_KIND_BODY | ATTACK_KIND_CHAOS_BLAST | ATTACK_KIND_BULLET | ATTACK_KIND_STICK |
              ATTACK_KIND_LASER | ATTACK_KIND_EXPLOSION)) == 0) {
            return;
        }
        m_recoveryTime = 2.0f;
        m_flags.Set(FLAG_RECOVERING);
        param.m_result = ATTACK_RESULT_DAMAGED;
        Toggle();
    }
}

void BASwitch::Toggle() {
    if (SwitchManager::Instance()->GetState(m_comId) == 1) {
        SwitchManager::Instance()->SetState(m_comId, 0);
        m_models[0]->RequestMotion(0, MOTION_OFF);
        ShowState(DISPLAY_OFF);

        boost::shared_ptr<Mission::Mission> mission =
            MissionManager::Instance()->GetMission(Mission::Type::Dark).lock();

        if (mission.get() != 0) {
            mission->AddCount(-1, Mission::Counter::Success);
        }
        SetSwitchRecordOff(m_comId);
    } else {
        SwitchManager::Instance()->SetState(m_comId, 1);
        m_models[0]->RequestMotion(0, MOTION_ON);
        ShowState(DISPLAY_ON);

        boost::shared_ptr<Mission::Mission> mission =
            MissionManager::Instance()->GetMission(Mission::Type::Dark).lock();

        if (mission.get() != 0) {
            mission->AddCount(1, Mission::Counter::Success);
        }
        m_flags.Set(FLAG_PENDING_ON_SOUND);
        SetSwitchRecordOn(m_comId);
    }

    AudioManager::Instance()->Play(SE_Z9057_BASWITCH1, &m_charInfo->m_position, 0,
                                   SE_OPTION_POSITION);
}

void BASwitch::SetupModels() {
    m_models[0] = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_models[0]->CreateModel(0, 0);
    m_models[1] = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_models[1]->CreateModel("blue", 0);
    m_models[2] = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_models[2]->CreateModel("red", 0);
    m_models[0]->SetupMotion(0);
    m_models[0]->EnableMotionYMove();
    m_models[0]->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo));

    boost::weak_ptr<CharaColliAttack> weakAttack = m_models[0]->CreateAttack(0);
    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->m_attackEnabled = false;
        attack->m_damageEnabled = true;
        attack->m_damageCallback = AttackCallback(boost::bind(&BASwitch::OnDamage, this, _1));
    }

    for (int i = 0; i < 3; i++) {
        if (m_models[i].get() != 0) {
            m_particleCtrls[i] = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrls[i];
            m_models[i]->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }
        if (m_particleCtrls[i].get() != 0) {
            m_particleCtrls[i]->PlayRefExternal(-1);
        }
    }
}

void BASwitch::ShowState(DisplayState state) {
    switch (state) {
    case DISPLAY_OFF:
        if (m_models[1].get() != 0) {
            m_models[1]->Show();
        }
        if (m_models[2].get() != 0) {
            m_models[2]->Hide();
        }
        if (m_particleCtrls[1].get() != 0) {
            m_particleCtrls[1]->Show();
        }
        if (m_particleCtrls[2].get() != 0) {
            m_particleCtrls[2]->Hide();
        }
        break;
    case DISPLAY_ON:
        if (m_models[2].get() != 0) {
            m_models[2]->Show();
        }
        if (m_models[1].get() != 0) {
            m_models[1]->Hide();
        }
        if (m_particleCtrls[2].get() != 0) {
            m_particleCtrls[2]->Show();
        }
        if (m_particleCtrls[1].get() != 0) {
            m_particleCtrls[1]->Hide();
        }
        break;
    }
}

void BASwitch::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_VACUUM:
        if (!m_flags.Test(FLAG_RECOVERING)) {
            Toggle();
            m_recoveryTime = 2.0f;
            m_flags.Set(FLAG_RECOVERING);
        }
        break;
    }
    command.m_flags |= CharCommand::FLAG_RECEIVED;
}

void BASwitch::Initialize() {
    RequestResource(s_modelFile, REQUEST_BIN);
}

void BASwitch::Finalize() {}

void BASwitch::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new BASwitch(parent, owner);
}

bool IsSwitchOn(s32 id) {
    return IsSwitchRecordOn(id);
}

void SaveSwitches() {
    SaveSwitchRecords();
}

SwitchRecord::SwitchRecord() {
    Clear();
}

void ClearSwitchRecords() {
    for (int i = 0; i < 4; i++) {
        s_switchRecords[i].Clear();
    }
}

void ResetSwitchRecordsOnFinish() {
    ClearSwitchRecords();
}

void ResetSwitchRecordsOnStartOver() {
    ClearSwitchRecords();
}

void RestoreSwitchRecords() {
    for (int i = 0; i < 4; i++) {
        s_switchRecords[i].Restore();
    }
}

bool IsSwitchRecordOn(s32 id) {
    for (int i = 0; i < 4; i++) {
        if (s_switchRecords[i].HasId(id)) {
            return s_switchRecords[i].on;
        }
    }
    return false;
}

void SetSwitchRecordOn(s32 id) {
    for (int i = 0; i < 4; i++) {
        if (s_switchRecords[i].HasId(id)) {
            s_switchRecords[i].id = id;
            s_switchRecords[i].on = true;
            return;
        }
    }
    for (int i = 0; i < 4; i++) {
        if (s_switchRecords[i].HasId(SWITCH_RECORD_FREE)) {
            s_switchRecords[i].id = id;
            s_switchRecords[i].on = true;
            return;
        }
    }
}

void SetSwitchRecordOff(s32 id) {
    for (int i = 0; i < 4; i++) {
        if (s_switchRecords[i].HasId(id)) {
            s_switchRecords[i].id = id;
            s_switchRecords[i].on = false;
            return;
        }
    }
    for (int i = 0; i < 4; i++) {
        if (s_switchRecords[i].HasId(SWITCH_RECORD_FREE)) {
            s_switchRecords[i].id = id;
            s_switchRecords[i].on = false;
            return;
        }
    }
}

void SaveSwitchRecords() {
    for (int i = 0; i < 4; i++) {
        s_switchRecords[i].Save();
    }
}

bool OnStageInitialize() {
    ClearSwitchRecords();
    return true;
}

bool OnStageResume() {
    RestoreSwitchRecords();
    return true;
}

bool OnStageStartOver() {
    ResetSwitchRecordsOnStartOver();
    return true;
}

bool OnStageFinish() {
    ResetSwitchRecordsOnFinish();
    return true;
}

} // namespace BASwitch

/* Descriptor for the "BA Switch" gadget type (name inferred). */
GadgetTypeInfo g_baSwitchGadgetTypeInfo = {
    "BA Switch",
    BASwitch::BASwitch::Initialize,
    BASwitch::BASwitch::Finalize,
    BASwitch::BASwitch::Create,
    0,
    0,
    0x1900,
    1,
    0,
    10,
    0,
};
