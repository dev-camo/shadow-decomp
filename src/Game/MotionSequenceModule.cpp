/* MotionSequenceModule's out-of-line members (class name from RTTI; file name inferred from the
 * class; behaviour in MotionSequenceModule.h). Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first); the kept copies of the inline fn_800C9484,
 * fn_800C9528 and fn_800C954C follow fn_800C9178, which calls fn_800C9484 directly and the other
 * two through the vtable. */
#include "Game/MotionSequenceModule.h"
#include "Game/MotionControl.h"

bool MotionSequenceModule::fn_800C961C(const UnkEnemyParaGroup_800C961C *group) {
    bool selected = false;
    if (group != 0 && group->entries != 0) {
        m_previousGroup = m_group;
        m_group = group;
        m_entryCount = group->count;
        field_0x18 = 1;
        field_0x10 = group->field_0x5;
        selected = true;
    }
    m_motion = -1;
    m_entryIndex = 0;
    field_0x34 = 0.0f;
    field_0x38 = 0.0f;
    field_0x30 = 0;
    field_0x1E = 0;
    return selected;
}

void MotionSequenceModule::fn_800C9554(_stMtnPlayWork *motion) {
    if (motion != 0) {
        field_0x1B = stMtnControlWorkFlag(motion, 0, 3, ST_MTN_FLAG_CTRL_READ) &&
                     !stMtnControlWorkFlag(motion, 0, 5, ST_MTN_FLAG_CTRL_READ);
        if (field_0x1B) {
            if (m_loop) {
                field_0x30++;
            } else {
                if (m_entryIndex + 1 >= m_group->count) {
                    m_finished = true;
                }
                field_0x1C = 1;
            }
        }
    }
}

void MotionSequenceModule::fn_800C9178(_stMtnPlayWork *motion, int motionBase, float dt) {
    if (motion == 0) {
        return;
    }

    bool start = false;
    field_0x1E = 0;
    if (field_0x18) {
        field_0x18 = 0;
        start = true;
        field_0x1C = 0;
    } else if (m_loop) {
        /* Original behaviour: the index saved before the call keeps only its low 16 bits,
         * sign-extended (extsh at 0x800C91E4, USA), and is compared with the whole index after
         * it. */
        short groupIndex = m_groupIndex;
        bool result = fn_800C954C();
        if (groupIndex != m_groupIndex) {
            start = true;
            field_0x1C = 0;
        }
        field_0x1E = result;
    }

    if (field_0x1C || field_0x1E) {
        if (m_entryIndex + 1 >= m_group->count) {
            m_finished = true;
            /* After the group's last entry: a non-negative field_0x10 is passed to fn_800C9484 as
             * the next group's index, -2 passes m_groupIndex again and -3 makes the virtual call
             * of fn_800C9528 (vtable offset 0x10); -1 and values below -3 do nothing. Each of the
             * three handled cases starts the entry whether or not a group is selected; only -2
             * and -3 clear field_0x1C (behaviour inferred). */
            if (field_0x10 < 0) {
                switch (field_0x10) {
                case -3:
                    fn_800C9528();
                    start = true;
                    field_0x1C = 0;
                    break;
                case -2:
                    fn_800C9484(m_groupIndex);
                    start = true;
                    field_0x1C = 0;
                    break;
                }
            } else {
                fn_800C9484(field_0x10);
                start = true;
            }
        } else {
            m_entryIndex++;
            start = true;
        }
    }

    if (start) {
        const UnkEnemyParaEntry_800C9178 *entry = &m_group->entries[m_entryIndex];
        m_motion = entry->field_0x0;
        if (m_motion < 0) {
            m_motion = m_data->groups[field_0x24].entries->field_0x0;
        }
        if (entry->field_0x6 > 0 && !field_0x1D) {
            stMtnPrepareBlendWithTarget(motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
            stMtnRequestBlendFrame(motion, 0, entry->field_0x6);
        } else {
            stMtnAbortBlend(motion, 0);
        }
        stMtnRequestSingleMotion(motion, m_motion + motionBase - 1);
        stMtnRequestStartFrame(motion, 0, entry->field_0x2);
        stMtnRequestEndFrame(motion, 0, entry->field_0x4);
        if (entry->field_0x7 & 3) {
            m_loop = 1;
            stMtnControlWorkFlag(motion, 0, ST_MTN_FLG_LOOP, ST_MTN_FLAG_CTRL_SET);
        } else {
            m_loop = 0;
        }
        field_0x30 = 0;
        field_0x38 = 0.0f;
    } else {
        field_0x38 += dt;
    }
    field_0x34 += dt;
    field_0x1D = 0;
    field_0x1C = 0;
    if (!field_0x1E) {
        m_finished = false;
    }
}
