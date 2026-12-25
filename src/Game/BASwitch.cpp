/* BASwitch::BASwitch (class name from RTTI; the gadget's descriptor is "BA Switch") and the table
 * of switch records that it keeps (behaviour in Game/BASwitch.h). File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The command handler and the base model attack object's callback are boost::function objects
 * built with boost::bind(&BASwitch::OnCommand, this, _1) and boost::bind(&BASwitch::OnAttack,
 * this, _1); their managers, invokers and copy functions come from the boost headers. */
#include "Game/BASwitch.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/MissionManager.h"
#include "Game/UnkManager_800CB69C.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

static const char *s_modelFile = "BASWITCH.BIN";

/* The heights of the target object and of the second object above the character info (names
 * inferred). */
static const float s_objectHeight = MetersToUnits(1.0f);
static const float s_object2Height = MetersToUnits(5.0f);

/* The table of switch records (name inferred). */
static BASwitch::SwitchRecord s_switchRecords[4];

namespace BASwitch {

const char *BASwitch::s_name = "BASwitch";

BASwitch::BASwitch(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = fn_8015CD90(0x8B, 4);
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&BASwitch::OnCommand, this, _1));
    CopyFromOwner(owner);
    SetupModels();

    m_object2 = fn_802B4254(MISSION_DARK, 0);
    fn_802B4510(m_object2.get(), 1);
    m_object = fn_801E7128(boost::weak_ptr<CharInfo>(m_charInfo), Target::Status::Vacuum);

    if (IsSwitchRecordOn(m_comId)) {
        fn_801690D0(UnkManager_800CB69C::Instance(), m_comId, 1);
        m_models[0]->fn_801608AC(0, 2);
        ShowState(2);
    } else {
        fn_801690D0(UnkManager_800CB69C::Instance(), m_comId, 0);
        m_models[0]->fn_801608AC(0, 1);
        ShowState(1);
    }

    UpdateModelMatrix();
}

BASwitch::~BASwitch() {
    fn_801E7108(m_object);
}

void BASwitch::UpdateBody(float dt) {
    if (m_flags.Test(1) && m_models[0]->fn_80160040(0)) {
        AudioManager::Instance()->Play(0x793A, &m_charInfo->m_position, 0, SE_OPTION_POSITION);
        m_flags.Reset(1);
    }

    for (int i = 0; i < 3; i++) {
        if (m_models[i].get() != 0) {
            m_models[i]->fn_80162FB0(dt);
        }
    }
    for (int i = 0; i < 3; i++) {
        if (m_targets[i].get() != 0) {
            m_targets[i]->fn_8016761C(dt);
        }
    }

    m_recoveryTime -= dt;
    if (m_recoveryTime <= 0.0f) {
        m_recoveryTime = 0.0f;
        m_flags.Reset(0);
    }

    switch (m_state) {
    case 0:
        m_state = 1;
        break;
    case 1:
    case 2:
        /* State 1, set above, has nothing more to do; nothing in this file stores 2, but the
         * original's dispatch tests for it. */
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
    m_state = 0;
    m_recoveryTime = 0.0f;
    m_flags.Clear();
}

void BASwitch::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = lbl_805E0720;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);

    for (int i = 0; i < 3; i++) {
        if (m_models[i].get() != 0) {
            m_models[i]->fn_801633DC(&matrix);
        }
    }

    if (m_object2.get() != 0) {
        Vector3 position = m_charInfo->m_position;
        position.y += s_object2Height;
        fn_802B44C8(m_object2.get(), &position);
    }

    if (m_object.get() != 0) {
        Vector3 position = m_charInfo->m_position;
        position.y += s_objectHeight;
        fn_800CCE38(m_object.get(), position);
    }
}

void BASwitch::OnAttack(AttackCallbackParam &param) {
    param.field_0x54 = 5;
    if (m_recoveryTime > 0.0f) {
        return;
    }
    if (m_state != 1) {
        return;
    }

    if (boost::shared_ptr<CharaColliAttack> attack = param.field_0x0.lock()) {
        if ((attack->field_0x40 & 0x3D1) == 0) {
            return;
        }
        m_recoveryTime = 2.0f;
        m_flags.Set(0);
        param.field_0x54 = 1;
        Toggle();
    }
}

void BASwitch::Toggle() {
    if (fn_8016904C(UnkManager_800CB69C::Instance(), m_comId) == 1) {
        fn_801690D0(UnkManager_800CB69C::Instance(), m_comId, 0);
        m_models[0]->fn_80160A84(0, 1);
        ShowState(1);

        boost::shared_ptr<Mission::Mission> mission =
            fn_800740E4(MissionManager::Instance(), MISSION_DARK).lock();

        if (mission.get() != 0) {
            mission->AddCount(-1, 0);
        }
        SetSwitchRecordOff(m_comId);
    } else {
        fn_801690D0(UnkManager_800CB69C::Instance(), m_comId, 1);
        m_models[0]->fn_80160A84(0, 2);
        ShowState(2);

        boost::shared_ptr<Mission::Mission> mission =
            fn_800740E4(MissionManager::Instance(), MISSION_DARK).lock();

        if (mission.get() != 0) {
            mission->AddCount(1, 0);
        }
        m_flags.Set(1);
        SetSwitchRecordOn(m_comId);
    }

    AudioManager::Instance()->Play(0x7939, &m_charInfo->m_position, 0, SE_OPTION_POSITION);
}

void BASwitch::SetupModels() {
    m_models[0] = fn_8015F800(RESOURCE_STAGE_GADGET, s_modelFile);
    m_models[0]->CreateModel(0, 0);
    m_models[1] = fn_8015F800(RESOURCE_STAGE_GADGET, s_modelFile);
    m_models[1]->CreateModel("blue", 0);
    m_models[2] = fn_8015F800(RESOURCE_STAGE_GADGET, s_modelFile);
    m_models[2]->CreateModel("red", 0);
    m_models[0]->SetupMotion(0);
    m_models[0]->fn_8015FF60();
    m_models[0]->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo));

    boost::weak_ptr<CharaColliAttack> weakAttack = m_models[0]->fn_80161428(0);
    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->field_0x54 = 0;
        attack->field_0x55 = 1;
        attack->field_0x1C = AttackCallback(boost::bind(&BASwitch::OnAttack, this, _1));
    }

    for (int i = 0; i < 3; i++) {
        if (m_models[i].get() != 0) {
            m_targets[i] = fn_80166AF4();

            UnkWeakHolder_800CC6C8 weakTarget;
            weakTarget.ptr = m_targets[i];
            m_models[i]->fn_8015FA78(fn_80169D00, &weakTarget);
        }
        if (m_targets[i].get() != 0) {
            m_targets[i]->PlayRefExternal(-1);
        }
    }
}

void BASwitch::ShowState(int state) {
    switch (state) {
    case 1:
        if (m_models[1].get() != 0) {
            m_models[1]->fn_8016271C();
        }
        if (m_models[2].get() != 0) {
            m_models[2]->fn_80162790();
        }
        if (m_targets[1].get() != 0) {
            m_targets[1]->fn_80166B70();
        }
        if (m_targets[2].get() != 0) {
            m_targets[2]->fn_80166C70();
        }
        break;
    case 2:
        if (m_models[2].get() != 0) {
            m_models[2]->fn_8016271C();
        }
        if (m_models[1].get() != 0) {
            m_models[1]->fn_80162790();
        }
        if (m_targets[2].get() != 0) {
            m_targets[2]->fn_80166B70();
        }
        if (m_targets[1].get() != 0) {
            m_targets[1]->fn_80166C70();
        }
        break;
    }
}

void BASwitch::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case 0x14:
        if (!m_flags.Test(0)) {
            Toggle();
            m_recoveryTime = 2.0f;
            m_flags.Set(0);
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
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);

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
