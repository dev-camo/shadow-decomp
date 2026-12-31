/* BossAfterCtrl (class name from RTTI): a task that BossCtrl's object creates for a boss, with its
 * nested Impl object (name inferred). File name inferred from the class. Method and member names
 * are inferred. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Boss/BossAfterCtrl.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossVarParam.h"
#include "Game/GameState/GameState.h"
#include "Game/System/SharedList.h"
#include "boost/shared_ptr.hpp"

/* Update walks the variables' control unit list and updates the units whose m_phase is
 * PHASE_AFTER_CTRL, which BossCtrl's object does not update, removing each one whose Update
 * returns true (behaviour inferred). It does not test the list pointer, which BossCtrl's object
 * clears in its destructor. */
class BossAfterCtrl::Impl {
  public:
    Impl(BossVarParam *param);
    /* Empty, but declared: checked_delete<BossAfterCtrl::Impl> (USA (GUPE8P) 0x801F1C88) tests
     * the pointer before calling operator delete, as the compiler does here when the class has a
     * destructor; without one it inlines a bare operator delete call into ~scoped_ptr. */
    ~Impl() {}
    void Update(float arg);

    /* 0x00 */ BossVarParam *m_param;
};
CHECK_SIZEOF(BossAfterCtrl::Impl, 0x4);

BossAfterCtrl::Impl::Impl(BossVarParam *param) : m_param(param) {}

void BossAfterCtrl::Impl::Update(float arg) {
    SharedList<BossCtrlUnit>::Iterator it(m_param->m_ctrlUnits->Begin());

    while (it != m_param->m_ctrlUnits->End()) {
        if ((*it)->GetPhase() == BossCtrlUnit::PHASE_AFTER_CTRL && (*it)->Update(arg)) {
            SharedList<BossCtrlUnit>::Iterator finished = it++;
            m_param->m_ctrlUnits->Erase(finished);
        } else {
            it++;
        }
    }
}

BossAfterCtrl::BossAfterCtrl(Task *parent, BossVarParam *param)
    : Task(parent), m_impl(new Impl(param)) {
    m_name = "AfterCtrl";
}

BossAfterCtrl::~BossAfterCtrl() {}

/* Valid only while m_impl, the variables it borrows and their control unit list are live: the list
 * pointer that BossCtrl's object installs (USA 0x8017A13C) and clears in its destructor
 * (0x80179FE0) is loaded without a null test (0x801F1D3C, and again in the loop). */
void BossAfterCtrl::Update(float dt) {
    m_impl->Update(g_gameState.frameTime.character.time);
}
