/* Mission::CountMission (class name from RTTI): a mission that counts successes and failures. File
 * name inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first); the object also emits Mission's two in-class virtual functions,
 * which its vtable uses, before these. */
#include "Game/Mission/CountMission.h"

namespace Mission {

CountMission::CountMission(int id, Type::Id type, int maxCount, int failureCount, int startCount,
                           int startFailures)
    : Mission(id, type), m_maxCount(maxCount), m_FailureCount(failureCount),
      m_startCount(startCount), m_startFailures(startFailures),
      m_countMessages(id, type, maxCount) {
    OnRestart();
}

CountMission::~CountMission() {}

int CountMission::GetCount(int counter) {
    if (counter == Counter::Success) {
        return m_count;
    }
    return m_failures;
}

int CountMission::GetMaxCount() {
    return m_maxCount;
}

int CountMission::GetFailureCount() {
    return m_FailureCount;
}

void CountMission::AddCount(int value, int counter) {
    if (counter == Counter::Success) {
        if (value < 0) {
            m_count += value;
            if (m_count < 0) {
                m_count = 0;
            }
        } else {
            m_count += value;
            m_countMessages.Update(m_count);
            if (m_count >= m_maxCount) {
                Complete();
            }
        }
    } else if (m_FailureCount != 0) {
        m_failures += value;
        if (m_failures >= m_FailureCount) {
            Fail();
        }
    }
}

void CountMission::SetCount(int value, int counter) {
    if (counter == Counter::Success) {
        if (value < 0) {
            m_count = 0;
        } else {
            m_count = value;
            m_countMessages.Update(m_count);
            if (m_count >= m_maxCount) {
                Complete();
            }
        }
    } else if (m_FailureCount != 0) {
        m_failures = value;
        if (m_failures >= m_FailureCount) {
            Fail();
        }
    }
}

void CountMission::SetMaxCount(int value, int counter) {
    if (counter == Counter::Success) {
        m_maxCount = value;
    } else {
        m_FailureCount = value;
    }
}

void CountMission::OnSave() {
    m_savedCount = m_count;
    m_savedFailures = m_failures;
    m_countMessages.Save();
}

void CountMission::OnContinue() {
    m_count = m_savedCount;
    m_failures = m_savedFailures;
    m_countMessages.Restore();
}

void CountMission::OnRestart() {
    m_count = m_savedCount = m_startCount;
    m_failures = m_savedFailures = m_startFailures;
    m_countMessages.Reset();
}

int CountMission::GetKind() {
    return Kind::Count;
}

} // namespace Mission
