/* SaveCycle::CycleTask, SaveCycle::CycleBase and the holder that switches between the save-cycle
 * phases (classes described in Game/SaveCycle.h and Game/UnkObject_802E472C.h). File name inferred
 * from the namespace. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/SaveCycle.h"
#include "Game/Singleton.h"
#include "Game/UnkObject_802E4908.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/shared_ptr.hpp"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* A byte and a word that the phases read and write through the accessors below (placeholder
 * names; meanings unknown). */
static bool lbl_805F0708;
static s32 lbl_805F070C;

UnkObject_802E4908::UnkObject_802E4908() : m_task(0), m_references(0) {}

Task *UnkObject_802E4908::fn_802E48A8() {
    m_references++;
    if (m_task != 0) {
        return m_task;
    }

    fn_80299FE0();
    m_task = fn_80299F14(UnkTaskManager_8001C4F8::Instance()->GetLayer(0));
    return m_task;
}

bool UnkObject_802E4908::fn_802E483C() {
    m_references--;
    if (m_references != 0) {
        return true;
    }

    if (m_task == 0) {
        return false;
    }

    m_task->Finish();
    m_task = 0;
    fn_80299F5C();
    return true;
}

namespace SaveCycle {

CycleBase::CycleBase(int mode) : m_mode(mode) {
    Singleton<UnkObject_802E4908, CreateStatic<UnkObject_802E4908> >::Instance()->fn_802E48A8();
}

CycleBase::~CycleBase() {
    Singleton<UnkObject_802E4908, CreateStatic<UnkObject_802E4908> >::Instance()->fn_802E483C();
}

bool CycleBase::fn_802E4798() {
    return false;
}

void CycleBase::fn_802E4794() {}

} // namespace SaveCycle

extern "C" void fn_802E478C(bool value) {
    lbl_805F0708 = value;
}

extern "C" bool fn_802E4784(void) {
    return lbl_805F0708;
}

extern "C" void fn_802E477C(s32 value) {
    lbl_805F070C = value;
}

extern "C" s32 fn_802E4774(void) {
    return lbl_805F070C;
}

UnkObject_802E472C::UnkObject_802E472C(int mode) {
    fn_802E3ED4(mode);
    lbl_805F0708 = false;
}

/* Matching workaround: #pragma auto_inline on/reset around ~UnkObject_802E472C() keeps
 * boost::checked_delete<UnkObject_802E472C> out of line under -inline noauto (without it,
 * scoped_ptr<UnkObject_802E472C>::~scoped_ptr expands checked_delete inline). Revisit if a cleaner
 * inline trigger is found. */
#pragma auto_inline on
UnkObject_802E472C::~UnkObject_802E472C() {}
#pragma auto_inline reset

void UnkObject_802E472C::fn_802E3ED4(int mode) {
    if (field_0x0 && mode == field_0x0->m_mode) {
        return;
    }

    field_0x0.reset();
    switch (mode) {
    case 1:
        field_0x0 = boost::shared_ptr<SaveCycle::CycleBase>(new SaveCycle::Load::Phase);
        break;
    case 2:
        field_0x0 = boost::shared_ptr<SaveCycle::CycleBase>(new SaveCycle::Save::Phase);
        break;
    case 3:
        field_0x0 = boost::shared_ptr<SaveCycle::CycleBase>(new SaveCycle::Check::Phase);
        break;
    case 8:
        field_0x0 = boost::shared_ptr<SaveCycle::CycleBase>(new SaveCycle::CheckModule::Phase);
        break;
    }
}

void UnkObject_802E472C::fn_802E3E7C() {
    if (field_0x0 && !field_0x0->fn_802E4798()) {
        fn_802E3ED4(0);
    }
}

void UnkObject_802E472C::fn_802E3E44() const {
    if (field_0x0) {
        field_0x0->fn_802E4794();
    }
}

bool UnkObject_802E472C::fn_802E3E34() {
    return field_0x0.get() == 0;
}

namespace SaveCycle {

CycleTask::CycleTask(Task *parent, int mode) : Task(parent), m_cycle(new UnkObject_802E472C(mode)) {
    m_name = "CycleTask";
    SetUpdateWhilePaused();
}

CycleTask::~CycleTask() {}

void CycleTask::Update(float dt) {
    m_cycle->fn_802E3E7C();
    m_cycle->fn_802E3E44();
}

} // namespace SaveCycle
