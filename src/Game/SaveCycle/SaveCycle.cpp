/* SaveCycle::CycleTask, SaveCycle::CycleBase, SaveCycle::CycleController and
 * SaveCycle::CardTaskOwner (classes described in SaveCycle.h, SaveCycleController.h and
 * SaveCycleCardTaskOwner.h). File name inferred from the namespace. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/SaveCycle/SaveCycle.h"
#include "Game/SaveCycle/SaveCycleCardTaskOwner.h"
#include "Game/SaveCycle/TMemoryCardCtrl.h"
#include "Game/Common/TaskManager.h"
#include "boost/shared_ptr.hpp"

/* Success flag of the cycle and result of CheckModule, accessed through the SaveCycle helpers below
 * (names inferred). */
static bool s_cycleSucceeded;
static u32 s_checkResult;

namespace SaveCycle {

CardTaskOwner::CardTaskOwner() : m_task(0), m_references(0) {}

Task *CardTaskOwner::Acquire() {
    m_references++;
    if (m_task) {
        return m_task;
    }

    TMemoryCardCtrl::Initialize();
    m_task = TMemoryCardCtrl::Create(TaskManager::Instance()->GetTaskRoot(TaskRoot::System));
    return m_task;
}

bool CardTaskOwner::Release() {
    m_references--;
    if (m_references != 0) {
        return true;
    }

    if (!m_task) {
        return false;
    }

    m_task->Finish();
    m_task = 0;
    TMemoryCardCtrl::Finalize();
    return true;
}

CycleBase::CycleBase(Mode mode) : m_mode(mode) {
    CardTaskOwner::Instance()->Acquire();
}

CycleBase::~CycleBase() {
    CardTaskOwner::Instance()->Release();
}

bool CycleBase::Update() {
    return false;
}

void CycleBase::Draw() {}

void SetCycleSucceeded(bool value) {
    s_cycleSucceeded = value;
}

bool IsCycleSucceeded() {
    return s_cycleSucceeded;
}

void SetCheckResult(u32 value) {
    s_checkResult = value;
}

u32 GetCheckResult() {
    return s_checkResult;
}

CycleController::CycleController(Mode mode) {
    SetMode(mode);
    s_cycleSucceeded = false;
}

CycleController::~CycleController() {}

void CycleController::SetMode(Mode mode) {
    if (m_phase && mode == m_phase->m_mode) {
        return;
    }

    m_phase.reset();
    switch (mode) {
    case MODE_LOAD:
        m_phase = boost::shared_ptr<CycleBase>(new Load::Phase);
        break;
    case MODE_SAVE:
        m_phase = boost::shared_ptr<CycleBase>(new Save::Phase);
        break;
    case MODE_CHECK:
        m_phase = boost::shared_ptr<CycleBase>(new Check::Phase);
        break;
    case MODE_CHECK_MODULE:
        m_phase = boost::shared_ptr<CycleBase>(new CheckModule::Phase);
        break;
    }
}

void CycleController::Update() {
    if (m_phase && m_phase->Update() == false) {
        SetMode(MODE_NONE);
    }
}

void CycleController::Draw() const {
    if (m_phase) {
        m_phase->Draw();
    }
}

bool CycleController::IsFinished() {
    return !m_phase.get();
}

CycleTask::CycleTask(Task *parent, Mode mode) : Task(parent), m_cycle(new CycleController(mode)) {
    m_name = "CycleTask";
    SetUpdateWhilePaused();
}

CycleTask::~CycleTask() {}

void CycleTask::Update(float dt) {
    m_cycle->Update();
    m_cycle->Draw();
}

} // namespace SaveCycle
