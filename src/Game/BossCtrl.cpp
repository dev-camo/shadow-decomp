/* BossCtrl (class name from RTTI): the task that a boss creates for its variables, with its object
 * UnkBossCtrlImpl_8017A108 (placeholder name). File name inferred from the class. Method and
 * member names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/BossCtrl.h"
#include "Game/BossAfterCtrl.h"
#include "Game/BossCharaColli.h"
#include "Game/BossCtrlUnit.h"
#include "Game/BossForceClear.h"
#include "Game/BossMotion.h"
#include "Game/BossRender.h"
#include "Game/BossTarget.h"
#include "Game/BossVarParam.h"
#include "Game/GameState.h"
#include "Game/UnkPtrList_80028B30.h"
#include "boost/shared_ptr.hpp"

/* The boss's control: the constructor creates the boss's other tasks under the boss task and
 * gives the variables the control unit list, to which the boss adds its units
 * (BossVarParam::AddCtrlUnit). Update makes three passes over the list, updating the units whose
 * m_phase is PHASE_PRE_MODE, then PHASE_MODE, then PHASE_POST_MODE, and removes each updated unit
 * whose Update returns true; a unit with another value is not updated here (behaviour
 * inferred). */
class UnkBossCtrlImpl_8017A108 {
  public:
    UnkBossCtrlImpl_8017A108(Task *parent, BossCtrl *ctrl, BossVarParam *param);
    ~UnkBossCtrlImpl_8017A108();
    void Update(float arg);

    /* 0x00 */ BossCtrl *m_ctrl;
    /* 0x04 */ Task *m_parent; /* the boss task */
    /* 0x08 */ BossVarParam *m_param;
    /* 0x0C */ UnkPtrList_80028B30<BossCtrlUnit> m_units;
};
CHECK_SIZEOF(UnkBossCtrlImpl_8017A108, 0x1C);

UnkBossCtrlImpl_8017A108::UnkBossCtrlImpl_8017A108(Task *parent, BossCtrl *ctrl,
                                                   BossVarParam *param)
    : m_ctrl(ctrl), m_parent(parent), m_param(param) {
    m_param->m_ctrlUnits = &m_units;
    new BossMotion(m_parent, m_param);
    new BossCharaColli(m_parent, m_param);
    new BossTarget(m_parent, m_param);
    new BossAfterCtrl(m_parent, m_param);
    m_param->m_render = new BossRender(m_parent, m_param);
    new BossForceClear(m_parent);
}

UnkBossCtrlImpl_8017A108::~UnkBossCtrlImpl_8017A108() {
    m_param->m_ctrlUnits = 0;
    m_units.Clear();
}

void UnkBossCtrlImpl_8017A108::Update(float arg) {
    for (int phase = BossCtrlUnit::PHASE_PRE_MODE; phase < BossCtrlUnit::PHASE_AFTER_CTRL;
         phase++) {
        UnkPtrList_80028B30<BossCtrlUnit>::Iterator it(m_units.Begin());

        while (it != m_units.End()) {
            BossCtrlUnit::Phase unitPhase = (*it)->m_phase;

            if (phase == unitPhase && (*it)->Update(arg)) {
                m_units.Erase(it++);
            } else {
                it++;
            }
        }
    }
}

BossCtrl::BossCtrl(Task *parent, BossVarParam *varParam)
    : Task(parent), m_impl(new UnkBossCtrlImpl_8017A108(parent, this, varParam)) {
    m_name = "Ctrl";
}

BossCtrl::~BossCtrl() {}

void BossCtrl::Update(float dt) {
    m_impl->Update(g_gameState.frameTime.character.time);
}
