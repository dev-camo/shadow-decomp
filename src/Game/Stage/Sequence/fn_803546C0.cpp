/* Fixed-capacity 64-entry FIFO queue used by StageSequence::PlayFlashback and
 * StageAction::FlashbackAction (file name placeholder; original type and file name unknown).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Stage/StageSequenceManager.h"

void FlashbackQueue::Clear() {
    m_count = 0;
}

void FlashbackQueue::Push(FlashbackEntry &entry) {
    m_entries[m_count] = entry;
    m_count++;
}

FlashbackEntry *FlashbackQueue::Pop() {
    if (m_count != 0) {
        static FlashbackEntry s_popped = m_entries[0];
        for (int i = 0; i < m_count - 1; ++i) {
            m_entries[i] = m_entries[i + 1];
        }
        m_count--;
        return &s_popped;
    }
    return 0;
}

FlashbackEntry *FlashbackQueue::Front() {
    if (m_count != 0) {
        return &m_entries[0];
    }
    return 0;
}
