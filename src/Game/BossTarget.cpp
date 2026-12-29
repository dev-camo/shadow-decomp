/* BossTarget (class name from RTTI): a task that BossCtrl's object creates for a boss, with its
 * object UnkBossTargetImpl_8017B218 (placeholder name). File name inferred from the class. Method
 * and member names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/BossTarget.h"
#include "Game/BossVarParam.h"
#include "Game/MotionUtility.h"
#include "Game/Target.h"
#include "Game/GameState.h"
#include "Game/UnkPtrList_80028B30.h"
#include "Game/MotionControl.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

/* The boss's targets: one Target for each entry of the list at BossParamTable::targets, created for
 * the boss's character info with the entry's first word. While the boss has a motion, Update moves
 * each target to the entry's offset transformed by the matrix of the entry's motion node, and
 * clears flag 0x1 of every target while the variables' m_damageDisabled is non-zero and sets it
 * otherwise (behaviour inferred). Two preconditions are unchecked. The factory Target::Create
 * assumes its allocation succeeds: when operator new fails, the branch at USA (GUPE8P) 0x801E7150
 * skips Target's constructor, but the null pointer still goes on to the registration at 0x801E7AF4,
 * which loads it at 0x801E7B08 and reads its word 0x30 at 0x801E7B0C. Update assumes that every
 * list entry holds a target and that the records still run in step with the targets, each with a
 * motion node that stMtnGetNodeTransform finds and a valid offset pointer. */
UnkBossTargetImpl_8017B218::UnkBossTargetImpl_8017B218(BossVarParam *param) : m_param(param) {
    const BossTargetDesc *record = m_param->m_paramTable->targets;
    /* Never used, but the original constructs and destroys it, too. */
    boost::shared_ptr<Target> target;

    while (record != 0 && record->flags != 0) {
        m_targets.PushBack(Target::Create(m_param->m_charInfo, record->flags));
        record++;
    }
    m_param->m_bossTarget = this;
}

UnkBossTargetImpl_8017B218::~UnkBossTargetImpl_8017B218() {
    if (m_targets.Size() > 0) {
        m_targets.Clear();
    }
    m_param->m_bossTarget = 0;
}

void UnkBossTargetImpl_8017B218::Update(float arg) {
    if (m_param->m_motion != 0) {
        UnkPtrList_80028B30<Target>::Iterator it;
        const BossTargetDesc *record;

        for (it = m_targets.Begin(), record = m_param->m_paramTable->targets; it != m_targets.End();
             it++, record++) {
            Matrix34 matrix;

            MotionMatrixToMatrix34(
                &matrix, &stMtnGetNodeTransform(m_param->m_motion, record->nodeId)->matrix);
            (*it)->SetPosition(matrix.TransformPoint(*record->offset));
            if (m_param->m_damageDisabled != 0 && ((*it)->m_flags & Target::Status::Enabled)) {
                (*it)->ClearFlags(Target::Status::Enabled);
            } else if (m_param->m_damageDisabled == 0 &&
                       !((*it)->m_flags & Target::Status::Enabled)) {
                (*it)->SetFlags(Target::Status::Enabled);
            }
        }
    }
}

BossTarget::BossTarget(Task *parent, BossVarParam *param)
    : Task(parent), m_impl(new UnkBossTargetImpl_8017B218(param)) {
    m_name = "Target";
}

BossTarget::~BossTarget() {}

void BossTarget::Update(float dt) {
    m_impl->Update(g_gameState.frameTime.character.time);
}
