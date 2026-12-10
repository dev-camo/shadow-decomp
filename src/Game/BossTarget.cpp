/* BossTarget (class name from RTTI): a task that BossCtrl's object creates for a boss, with its
 * object UnkBossTargetImpl_8017B218 (placeholder name). File name inferred from the class. Method
 * and member names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/BossTarget.h"
#include "Game/BossVarParam.h"
#include "Game/Target.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkPtrList_80028B30.h"
#include "Game/fn_804157E8_motion_control.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

/* The boss's targets: one Target for each entry of the list at UnkBossParamTable::field_0x18,
 * created for the boss's character info with the entry's first word. While the boss has a motion,
 * Update moves each target to the entry's offset transformed by the matrix of the entry's motion
 * node, and clears flag 0x1 of every target while the variables' field_0x18 is non-zero and sets it
 * otherwise (behaviour inferred).
 * Two preconditions are unchecked. The factory fn_801E7128 assumes its allocation succeeds: when
 * operator new fails, the branch at USA (GUPE8P) 0x801E7150 skips Target's constructor, but the
 * null pointer still goes on to the registration at 0x801E7AF4, which loads it at 0x801E7B08 and
 * reads its word 0x30 at 0x801E7B0C. Update assumes that every list entry holds a target and that
 * the records still run in step with the targets, each with a motion node that fn_80415E70 finds
 * and a valid offset pointer. */
class UnkBossTargetImpl_8017B218 {
  public:
    UnkBossTargetImpl_8017B218(BossVarParam *param);
    ~UnkBossTargetImpl_8017B218();
    void Update(float arg);

    /* 0x00 */ UnkPtrList_80028B30<Target> m_targets;
    /* 0x10 */ BossVarParam *m_param;
};
CHECK_SIZEOF(UnkBossTargetImpl_8017B218, 0x14);

UnkBossTargetImpl_8017B218::UnkBossTargetImpl_8017B218(BossVarParam *param) : m_param(param) {
    const UnkBossParamRecord2 *record = m_param->field_0x4->field_0x18;
    /* Matching workaround: an unused shared_ptr<Target>. The original constructs a
     * shared_ptr<Target> at stack offset 0x18 before the loop (USA (GUPE8P) 0x8017B248) and
     * destroys it after the loop (0x8017B2BC), while the factory's result uses a separate temporary
     * at 0x8; without this local the constructor is 0xAC bytes instead of 0xC0 and, compared by
     * position, 43 of the original's 48 words differ. Revisit if a use of this pointer in the
     * original source is found. */
    boost::shared_ptr<Target> target;

    while (record != 0 && record->field_0x0 != 0) {
        m_targets.PushBack(fn_801E7128(m_param->m_charInfo, record->field_0x0));
        record++;
    }
    m_param->field_0x64 = this;
}

/* Matching workaround: auto_inline around this destructor. The original keeps checked_delete<T>
 * out of line and emits this destructor at its definition; with the stock GC/2.7 compiler and
 * -inline noauto that needs auto_inline here. A tooling constraint, not a claim about the original
 * source; revisit if a destructor called from checked_delete turns out to be inlined in the
 * original. */
#pragma auto_inline on
UnkBossTargetImpl_8017B218::~UnkBossTargetImpl_8017B218() {
    if (m_targets.Size() > 0) {
        m_targets.Clear();
    }
    m_param->field_0x64 = 0;
}
#pragma auto_inline reset

void UnkBossTargetImpl_8017B218::Update(float arg) {
    if (m_param->field_0x3C != 0) {
        UnkPtrList_80028B30<Target>::Iterator it;
        const UnkBossParamRecord2 *record;

        for (it = m_targets.Begin(), record = m_param->field_0x4->field_0x18; it != m_targets.End();
             it++, record++) {
            Fn8040Matrix34 matrix;

            fn_80016370(&matrix, &fn_80415E70(m_param->field_0x3C, record->field_0x4)->matrix);
            fn_800CCE38((*it).get(), fn_8040B67C(matrix, *record->field_0x8));
            if (m_param->field_0x18 != 0 && ((*it)->m_flags & 1)) {
                (*it)->ClearFlags(1);
            } else if (m_param->field_0x18 == 0 && !((*it)->m_flags & 1)) {
                (*it)->SetFlags(1);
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
    m_impl->Update(lbl_8057D6A0.field_0xC.field_0x14);
}
