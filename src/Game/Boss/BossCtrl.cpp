/* BossCtrl (RTTI name). The file, method and member names are inferred.
 * The definitions run in reverse address order because MWCC defers inlining. */
#include "Game/Boss/BossCtrl.h"
#include "Game/Boss/BossAfterCtrl.h"
#include "Game/Boss/BossCharaColli.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossForceClear.h"
#include "Game/Boss/BossMotion.h"
#include "Game/Boss/BossRender.h"
#include "Game/Boss/BossTarget.h"
#include "Game/Boss/BossVarParam.h"
#include "Game/GameState/GameState.h"
#include "Game/System/SharedList.h"
#include "boost/shared_ptr.hpp"

/* The boss's control: the constructor creates the boss's other tasks under the boss task and
 * gives the variables the control unit list, to which the boss adds its units
 * (BossVarParam::AddCtrlUnit). Update makes three passes over the list, updating the units whose
 * m_phase is PHASE_PRE_MODE, then PHASE_MODE, then PHASE_POST_MODE, and removes each updated unit
 * whose Update returns true; a unit with another value is not updated here (behaviour
 * inferred). */
class BossCtrl::Impl {
  public:
    Impl(Task *parent, BossCtrl *ctrl, BossVarParam *param);
    ~Impl();
    void Update(float dt);

    /* 0x00 */ BossCtrl *m_ctrl;
    /* 0x04 */ Task *m_parent; /* the boss task */
    /* 0x08 */ BossVarParam *m_param;
    /* 0x0C */ SharedList<BossCtrlUnit> m_units;
};
CHECK_SIZEOF(BossCtrl::Impl, 0x1C);

BossCtrl::Impl::Impl(Task *parent, BossCtrl *ctrl, BossVarParam *param)
    : m_ctrl(ctrl), m_parent(parent), m_param(param) {
    m_param->m_ctrlUnits = &m_units;
    new BossMotion(m_parent, m_param);
    new BossCharaColli(m_parent, m_param);
    new BossTarget(m_parent, m_param);
    new BossAfterCtrl(m_parent, m_param);
    m_param->m_render = new BossRender(m_parent, m_param);
    new BossForceClear(m_parent);
}

BossCtrl::Impl::~Impl() {
    m_param->m_ctrlUnits = 0;
    m_units.Clear();
}

void BossCtrl::Impl::Update(float dt) {
    for (int phase = BossCtrlUnit::PHASE_PRE_MODE; phase < BossCtrlUnit::PHASE_AFTER_CTRL;
         phase++) {
        SharedList<BossCtrlUnit>::Iterator it(m_units.Begin());

        while (it != m_units.End()) {
            if (phase == (*it)->GetPhase() && (*it)->Update(dt)) {
                SharedList<BossCtrlUnit>::Iterator finished = it++;
                m_units.Erase(finished);
            } else {
                it++;
            }
        }
    }
}

BossCtrl::BossCtrl(Task *parent, BossVarParam *varParam)
    : Task(parent), m_impl(new Impl(parent, this, varParam)) {
    m_name = "Ctrl";
}

BossCtrl::~BossCtrl() {}

void BossCtrl::Update(float dt) {
    m_impl->Update(g_gameState.frameTime.character.time);
}
