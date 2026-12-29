/* MotionSequenceModule's out-of-line members (class name from RTTI; file name inferred from the
 * class; behaviour in MotionSequenceModule.h). Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first); the kept copies of the inline SelectSequence,
 * SelectDefaultSequence and IsLoopFinished follow Update, which calls SelectSequence directly and
 * the other two through the vtable. */
#include "Game/MotionSequenceModule.h"
#include "Game/MotionControl.h"

bool MotionSequenceModule::SetSequence(const MotionSequence *sequence) {
    bool selected = false;
    if (sequence != 0 && sequence->entries != 0) {
        m_previousSequence = m_sequence;
        m_sequence = sequence;
        m_entryCount = sequence->count;
        m_sequenceChanged = true;
        m_next = sequence->next;
        selected = true;
    }
    m_motion = -1;
    m_entryIndex = 0;
    m_sequenceTime = 0.0f;
    m_entryTime = 0.0f;
    m_loopCount = 0;
    m_loopFinished = false;
    return selected;
}

void MotionSequenceModule::CheckMotionEnd(_stMtnPlayWork *motion) {
    if (motion != 0) {
        /* Flag 3: the motion has reached its end (MOTION_PLAYER_FLAG_400000). Flag 5: a blend is
         * under way (MOTION_BLEND_FLAG_1). */
        m_motionEnded = stMtnControlWorkFlag(motion, 0, 3, ST_MTN_FLAG_CTRL_READ) &&
                        !stMtnControlWorkFlag(motion, 0, 5, ST_MTN_FLAG_CTRL_READ);
        if (m_motionEnded) {
            if (m_loop) {
                m_loopCount++;
            } else {
                if (m_entryIndex + 1 >= m_sequence->count) {
                    m_finished = true;
                }
                m_entryFinished = true;
            }
        }
    }
}

void MotionSequenceModule::Update(_stMtnPlayWork *motion, int motionBase, float dt) {
    if (motion == 0) {
        return;
    }

    bool start = false;
    m_loopFinished = false;
    if (m_sequenceChanged) {
        m_sequenceChanged = false;
        start = true;
        m_entryFinished = false;
    } else if (m_loop) {
        /* Original behaviour: the index saved before the call keeps only its low 16 bits,
         * sign-extended (extsh at 0x800C91E4, USA), and is compared with the whole index after
         * it. */
        short sequenceIndex = m_sequenceIndex;
        bool result = IsLoopFinished();
        if (sequenceIndex != m_sequenceIndex) {
            start = true;
            m_entryFinished = false;
        }
        m_loopFinished = result;
    }

    if (m_entryFinished || m_loopFinished) {
        if (m_entryIndex + 1 >= m_sequence->count) {
            m_finished = true;
            /* Each of the three cases below starts an entry even when no sequence could be
             * selected. */
            if (m_next < 0) {
                switch (m_next) {
                case NEXT_SEQUENCE_DEFAULT:
                    SelectDefaultSequence();
                    start = true;
                    m_entryFinished = false;
                    break;
                case NEXT_SEQUENCE_SAME:
                    SelectSequence(m_sequenceIndex);
                    start = true;
                    m_entryFinished = false;
                    break;
                }
            } else {
                SelectSequence(m_next);
                start = true;
            }
        } else {
            m_entryIndex++;
            start = true;
        }
    }

    if (start) {
        const MotionSequenceEntry *entry = &m_sequence->entries[m_entryIndex];
        m_motion = entry->motion;
        if (m_motion < 0) {
            m_motion = m_table->sequences[m_defaultSequence].entries->motion;
        }
        if (entry->blendFrames > 0 && !m_firstUpdate) {
            stMtnPrepareBlendWithTarget(motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
            stMtnRequestBlendFrame(motion, 0, entry->blendFrames);
        } else {
            stMtnAbortBlend(motion, 0);
        }
        stMtnRequestSingleMotion(motion, m_motion + motionBase - 1);
        stMtnRequestStartFrame(motion, 0, entry->startFrame);
        stMtnRequestEndFrame(motion, 0, entry->endFrame);
        if (entry->loopFlags & (MOTION_LOOP | MOTION_LOOP_IN_AIR)) {
            m_loop = true;
            stMtnControlWorkFlag(motion, 0, ST_MTN_FLG_LOOP, ST_MTN_FLAG_CTRL_SET);
        } else {
            m_loop = false;
        }
        m_loopCount = 0;
        m_entryTime = 0.0f;
    } else {
        m_entryTime += dt;
    }
    m_sequenceTime += dt;
    m_firstUpdate = false;
    m_entryFinished = false;
    if (!m_loopFinished) {
        m_finished = false;
    }
}
