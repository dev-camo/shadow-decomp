/* The manager of the set data (SetManager) and the task that updates it. File name inferred from
 * the task's class, which is known from RTTI. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first).
 *
 * The borders (USA (GUPE8P) 0x800CB3AC-0x800CBA58) are inferred. The manager calls small functions
 * of the set objects, SetDataControl::GetAdapters for example, which GC/2.7 would expand if they
 * were in this file. The PS2 release (SLUS-21261) has the function that follows here,
 * BuildSettings::Init, far from the manager (0x40D920 and 0x2DAFA0). */
#include "Game/Set/SetManagerTask.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Set/SetDataControl.h"
#include "Game/GameState/GameState.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Set/SetManager.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Set/SetFileName.h"
#include "Game/Stage/StageManager.h"
#include "Game/Math/Geometry.h"

using SonicteamUSA::System::Camera::CameraManager;

SetManager::SetManager() {
    m_dataControl = new SetDataControl;
    m_enabled = 1;
}

SetManager::~SetManager() {
    if (m_dataControl) {
        delete m_dataControl;
        m_dataControl = 0;
    }
    m_enabled = 0;
}

void SetManager::Load(int stageNumber, Stage::Id stage) {
    char commonPath[32];
    char difficultyPath[32];
    char normalPath[32];
    char path[32];

    InitializeSetAdapterFlags();
    m_dataControl->LoadBitTable("setid.bin");
    m_dataControl->SelectGadgetTypes(g_gadgetTypeInfos, stage);
    GetCommonSetFileName(commonPath, sizeof(commonPath), stageNumber);
    m_dataControl->Load(commonPath);
    if (g_gameState.sequence.isHardMode) {
        GetHardSetFileName(difficultyPath, sizeof(difficultyPath), stageNumber);
        m_dataControl->Load(difficultyPath, SetAdapter::FLAG_HARD_SET,
                            SetAdapter::FLAG_COMMON_SET | SetAdapter::FLAG_NORMAL_SET |
                                SetAdapter::FLAG_DS1_SET);
    } else {
        GetNormalSetFileName(normalPath, sizeof(normalPath), stageNumber);
        m_dataControl->Load(normalPath, SetAdapter::FLAG_NORMAL_SET,
                            SetAdapter::FLAG_COMMON_SET | SetAdapter::FLAG_HARD_SET |
                                SetAdapter::FLAG_DS1_SET);
    }
    GetDs1SetFileName(path, sizeof(path), stageNumber);
    m_dataControl->Load(path, SetAdapter::FLAG_DS1_SET,
                        SetAdapter::FLAG_COMMON_SET | SetAdapter::FLAG_NORMAL_SET |
                            SetAdapter::FLAG_HARD_SET);
    m_dataControl->InitializeGadgetTypes(g_gadgetTypeInfos);
    m_dataControl->m_types = g_gadgetTypeInfos;
    m_dataControl->SetUpSetAdapter();
    m_enabled = 1;
}

void SetManager::Unload() {
    m_dataControl->FinalizeGadgetTypes(g_gadgetTypeInfos);
    m_dataControl->Unload();
    m_dataControl->UnloadBitTable();
    FinalizeSetAdapterFlags();
}

void SetManager::FinishForRestart() {
    if (m_dataControl) {
        m_dataControl->FinishForRestart();
        m_enabled = 0;
    }
}

void SetManager::Restart() {
    if (m_dataControl) {
        m_dataControl->Restart();
        m_enabled = 1;
    }
    SwitchManager::Instance()->Restart();
}

void SetManager::FinishForContinue() {
    if (m_dataControl) {
        m_dataControl->FinishForContinue();
        m_enabled = 0;
    }
}

void SetManager::Continue() {
    if (m_dataControl) {
        m_dataControl->Continue();
        m_enabled = 1;
    }
    SwitchManager::Instance()->Continue();
}

void SetManager::Update(float dt) {
    if (!m_enabled) {
        return;
    }
    if (!m_dataControl) {
        return;
    }
    if (!IsStageInitialized()) {
        return;
    }
    if (ResourceManager::Instance()->IsLoading()) {
        return;
    }
    if (g_gameState.currentStage.isTwoPlayer) {
        const Vector3 &position0 = CameraManager::Instance()->GetEye(0);
        const Vector3 &position1 = CameraManager::Instance()->GetEye(1);
        m_dataControl->Update(&position0, &position1);
    } else {
        const Vector3 &position = CameraManager::Instance()->GetEye(0);
        m_dataControl->Update(&position);
    }
}

SetAdapter *SetManager::GetAdapters(int comId) {
    if (m_dataControl) {
        return m_dataControl->GetAdapters(comId);
    }
    return 0;
}

void SetManager::RemoveAdapter(int comId, SetAdapter *adapter) {
    if (m_dataControl) {
        m_dataControl->RemoveAdapter(comId, adapter);
    }
}

void SetManager::Save() {
    if (m_dataControl) {
        m_dataControl->Save();
    }
}

void SetManager::Suspend() {
    if (m_dataControl) {
        m_dataControl->Suspend();
    }
    SuspendSetAdapters();
}

void SetManager::Resume() {
    if (m_dataControl) {
        m_dataControl->Resume();
    }
    ResumeSetAdapters();
}

void SetManager::ForEachAdapter(SetAdapterCallback callback, SetAdapterEventArgs *args) {
    if (m_dataControl) {
        m_dataControl->ForEachAdapter(callback, args);
    }
}

const char *SetManagerTask::s_name = "SetManagerTask";

SetManagerTask::SetManagerTask(Task *parent) : Task(parent) {
    m_name = s_name;
}

SetManagerTask::~SetManagerTask() {}

void SetManagerTask::Update(float dt) {
    SetManager::Instance()->Update(dt);
}
