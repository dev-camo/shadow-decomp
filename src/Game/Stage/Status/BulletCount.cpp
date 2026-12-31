/* The functions of BulletCount (file name from the class; StageStatus.h says why each part has a
 * file of its own). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Stage/Status/BulletCount.h"

void BulletCount::Set(int count) {
    m_count = count;
}

int BulletCount::Add(int amount) {
    m_count += amount;
    if (m_count >= 999) {
        m_count = 999;
    } else if (m_count < 0) {
        m_count = 0;
    }
    return m_count;
}

int BulletCount::Get() const {
    return m_count;
}
