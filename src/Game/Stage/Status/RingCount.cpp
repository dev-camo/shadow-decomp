/* The functions of RingCount (file name from the class; StageStatus.h says why each part has a file
 * of its own). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Stage/Status/RingCount.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/StageInfoTable.h"

void RingCount::Reset() {
    const StageInfo *record = StageInfoTable::Instance()->GetRecord(g_gameState.currentStage.stage);
    if (record->flags & StageInfo::FLAG_LAST_BOSS) {
        m_count = 50;
    } else {
        m_count = 0;
    }
}

int RingCount::Add(int amount) {
    m_count += amount;
    if (m_count >= 1000) {
        int total = m_count;
        m_count = total % 1000;
        return total / 1000;
    } else if (m_count < 0) {
        m_count = 0;
        return 0;
    }
    return 0;
}

int RingCount::Get() const {
    return m_count;
}
