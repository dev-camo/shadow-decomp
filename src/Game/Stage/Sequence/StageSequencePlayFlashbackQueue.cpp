/* The queue of flashbacks, which StageSequence::PlayFlashback fills and
 * StageAction::FlashbackAction reads too: 64 entries, first in, first out. The file name is
 * inferred: here the files are linked in alphabetical order, and USA (GUPE8P), the PS2 release
 * (SLUS-21261, 0x65EBD0) and the North American Xbox release (0x23C3D0) all have this one between
 * StageSequencePlayFlashback and StageSequencePlayHard. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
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
