/* BossAfterCtrl (class name from RTTI): a task that BossCtrl's object creates for a boss, with its
 * object UnkBossAfterCtrlImpl_801F1E1C (placeholder name). File name inferred from the class.
 * Method and member names are inferred. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/BossAfterCtrl.h"
#include "Game/BossCtrlUnit.h"
#include "Game/BossVarParam.h"
#include "Game/GameState.h"
#include "Game/UnkPtrList_80028B30.h"
#include "boost/shared_ptr.hpp"

/* Update walks the variables' control unit list and updates the units whose m_phase is
 * PHASE_AFTER_CTRL, which BossCtrl's object does not update, removing each one whose Update
 * returns true (behaviour inferred). It does not test the list pointer, which BossCtrl's object
 * clears in its destructor. */
class UnkBossAfterCtrlImpl_801F1E1C {
  public:
    UnkBossAfterCtrlImpl_801F1E1C(BossVarParam *param);
    /* Empty, but declared: checked_delete<UnkBossAfterCtrlImpl_801F1E1C> (USA (GUPE8P) 0x801F1C88)
     * tests the pointer before calling operator delete, as the compiler does here when the class
     * has a destructor; without one it inlines a bare operator delete call into ~scoped_ptr. */
    ~UnkBossAfterCtrlImpl_801F1E1C() {}
    void Update(float arg);

    /* 0x00 */ BossVarParam *m_param;
};
CHECK_SIZEOF(UnkBossAfterCtrlImpl_801F1E1C, 0x4);

UnkBossAfterCtrlImpl_801F1E1C::UnkBossAfterCtrlImpl_801F1E1C(BossVarParam *param)
    : m_param(param) {}

void UnkBossAfterCtrlImpl_801F1E1C::Update(float arg) {
    UnkPtrList_80028B30<BossCtrlUnit>::Iterator it(m_param->m_ctrlUnits->Begin());

    while (it != m_param->m_ctrlUnits->End()) {
        BossCtrlUnit::Phase unitPhase = (*it)->m_phase;

        if (unitPhase == BossCtrlUnit::PHASE_AFTER_CTRL && (*it)->Update(arg)) {
            m_param->m_ctrlUnits->Erase(it++);
        } else {
            it++;
        }
    }
}

BossAfterCtrl::BossAfterCtrl(Task *parent, BossVarParam *param)
    : Task(parent), m_impl(new UnkBossAfterCtrlImpl_801F1E1C(param)) {
    m_name = "AfterCtrl";
}

BossAfterCtrl::~BossAfterCtrl() {}

/* Valid only while m_impl, the variables it borrows and their control unit list are live: the list
 * pointer that BossCtrl's object installs (USA 0x8017A13C) and clears in its destructor
 * (0x80179FE0) is loaded without a null test (0x801F1D3C, and again in the loop). */
void BossAfterCtrl::Update(float dt) {
    m_impl->Update(g_gameState.frameTime.character.time);
}
