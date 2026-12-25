/* The manager of the set data (SetManager) and the task that updates it. File name inferred from
 * the task's class, which is known from RTTI. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first).
 *
 * The borders (USA (GUPE8P) 0x800CB3AC-0x800CBA58) are inferred. The manager calls small functions
 * of the set objects, SetDataControl::GetAdapters for example, which GC/2.7 would expand if they
 * were in this file. The PS2 release (SLUS-21261) has the function that follows here, fn_800CBA58,
 * far from the manager (0x40D920 and 0x2DAFA0). */
#include "Game/SetManagerTask.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/SetDataControl.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkManager_800CB69C.h"
#include "Game/SetManager.h"
#include "Game/UnkResource_80012700.h"
#include "Game/SetFileName.h"
#include "Game/fn_80177CF8.h"
#include "Game/fn_8040_vector_types.h"

SetManager::SetManager() {
    m_dataControl = new SetDataControl;
    m_enabled = 1;
}

SetManager::~SetManager() {
    if (m_dataControl != 0) {
        delete m_dataControl;
        m_dataControl = 0;
    }
    m_enabled = 0;
}

void SetManager::Load(int stageNumber, int stageIndex) {
    char commonPath[32];
    char difficultyPath[32];
    char normalPath[32];
    char path[32];

    InitializeSetAdapterFlags();
    m_dataControl->LoadBitTable("setid.bin");
    m_dataControl->SelectGadgetTypes(lbl_8052B080, stageIndex);
    GetCommonSetFileName(commonPath, sizeof(commonPath), stageNumber);
    m_dataControl->Load(commonPath);
    if (lbl_8057D6A0.field_0xCC.field_0x59 != 0) {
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
    m_dataControl->InitializeGadgetTypes(lbl_8052B080);
    m_dataControl->m_types = lbl_8052B080;
    m_dataControl->SetUpSetAdapter();
    m_enabled = 1;
}

void SetManager::Unload() {
    m_dataControl->FinalizeGadgetTypes(lbl_8052B080);
    m_dataControl->Unload();
    m_dataControl->UnloadBitTable();
    FinalizeSetAdapterFlags();
}

void SetManager::FinishForRestart() {
    if (m_dataControl != 0) {
        m_dataControl->FinishForRestart();
        m_enabled = 0;
    }
}

void SetManager::Restart() {
    if (m_dataControl != 0) {
        m_dataControl->Restart();
        m_enabled = 1;
    }
    fn_801691F4(UnkManager_800CB69C::Instance());
}

void SetManager::FinishForContinue() {
    if (m_dataControl != 0) {
        m_dataControl->FinishForContinue();
        m_enabled = 0;
    }
}

void SetManager::Continue() {
    if (m_dataControl != 0) {
        m_dataControl->Continue();
        m_enabled = 1;
    }
    fn_80169174(UnkManager_800CB69C::Instance());
}

void SetManager::Update(float dt) {
    if (m_enabled != 0 && m_dataControl != 0 && fn_80177CF8() &&
        UnkResourceManager_800122D4::Instance()->m_loadingCount == 0) {
        if (lbl_8057D6A0.field_0xA8.field_0xA != 0) {
            const Vector3 &position0 = UnkManager_80009548::Instance()->GetStart(0);
            const Vector3 &position1 = UnkManager_80009548::Instance()->GetStart(1);
            m_dataControl->Update(&position0, &position1);
        } else {
            const Vector3 &position = UnkManager_80009548::Instance()->GetStart(0);
            m_dataControl->Update(&position);
        }
    }
}

SetAdapter *SetManager::GetAdapters(int comId) {
    if (m_dataControl != 0) {
        return m_dataControl->GetAdapters(comId);
    }
    return 0;
}

void SetManager::RemoveAdapter(int comId, SetAdapter *adapter) {
    if (m_dataControl != 0) {
        m_dataControl->RemoveAdapter(comId, adapter);
    }
}

void SetManager::Save() {
    if (m_dataControl != 0) {
        m_dataControl->Save();
    }
}

void SetManager::Suspend() {
    if (m_dataControl != 0) {
        m_dataControl->Suspend();
    }
    SuspendSetAdapters();
}

void SetManager::Resume() {
    if (m_dataControl != 0) {
        m_dataControl->Resume();
    }
    ResumeSetAdapters();
}

void SetManager::ForEachAdapter(SetAdapterCallback callback, SetAdapterEventArgs *args) {
    if (m_dataControl != 0) {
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
