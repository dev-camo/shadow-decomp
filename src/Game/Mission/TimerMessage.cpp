/* Mission::TimerMessageManage and Mission::TimerMessage (class names from RTTI): the message
 * manager of a timer mission and its messages. File name inferred from the classes. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
/* Matching workaround: including vector before the shared pointer places clear after
 * dispose and get_deleter. The reverse order emits clear first. Revisit when the original
 * include order is known. */
#include <vector>
#include "Game/Mission/TimerMessage.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Math/NearZero.h"
#include "Game/Math/Geometry.h"
#include <algorithm>

namespace Mission {

typedef boost::shared_ptr<TimerMessage> TimerMessagePtr;

TimerMessage::TimerMessage(const MessageRecord *record, float time) : Message(record) {
    switch (record->mode) {
    case MessageRecord::TIMER_ELAPSED:
        m_triggerTime = time - m_record->value;
        break;
    case MessageRecord::TIMER_RATIO:
        m_triggerTime = time * m_record->value;
        break;
    case MessageRecord::TIMER_REMAINING:
        m_triggerTime = m_record->value;
        break;
    default:
        m_triggerTime = MESSAGE_TIME_NONE;
        break;
    }
}

TimerMessage::~TimerMessage() {}

/* The order in which Reset sorts the messages: ascending by m_triggerTime (name inferred). */
static bool CompareTimeAscending(TimerMessagePtr a, TimerMessagePtr b) {
    return a->m_triggerTime < b->m_triggerTime;
}

TimerMessageManage::TimerMessageManage(int id, Type::Id missionType, float duration)
    : MessageManage(id, missionType), m_duration(duration), m_nextTime(MESSAGE_TIME_NONE) {
    m_messages.reserve(m_recordCount);
    m_savedMessages.reserve(m_recordCount);
    Reset();
}

TimerMessageManage::~TimerMessageManage() {}

void TimerMessageManage::Update(float time) {
    while (m_nextTime >= 0.0f || IsNearZero(m_nextTime)) {
        if (!(time <= m_nextTime || IsNearEqual(time, m_nextTime))) {
            return;
        }
        Type::Id selected = MissionManager::Instance()->m_selected;
        // The copy of the message is destroyed before the message is removed from the list.
        {
            TimerMessagePtr message = m_messages.back();
            const MessageRecord *record = message->m_record;
            if (record->targetMissionType == Type::None && m_missionType == selected) {
                message->Show(m_missionType);
            } else if (record->targetMissionType == selected) {
                message->Show(record->targetMissionType);
            }
        }
        m_messages.pop_back();
        UpdateNextTime();
    }
}

/* This and Restore copy each element into a local shared_ptr before push_back: the original calls
 * the copy constructor into a stack temporary and destroys it after push_back. push_back(*it)
 * emits no copy and makes each function 24 bytes shorter. */
void TimerMessageManage::Save() {
    m_savedMessages.clear();
    for (std::vector<TimerMessagePtr>::iterator it = m_messages.begin(); it != m_messages.end();
         it++) {
        TimerMessagePtr message = *it;
        m_savedMessages.push_back(message);
    }
}

void TimerMessageManage::Restore() {
    m_messages.clear();
    for (std::vector<TimerMessagePtr>::iterator it = m_savedMessages.begin();
         it != m_savedMessages.end(); it++) {
        TimerMessagePtr message = *it;
        m_messages.push_back(message);
    }
    UpdateNextTime();
}

void TimerMessageManage::Reset() {
    m_messages.clear();
    m_savedMessages.clear();
    if (m_records) {
        for (u32 i = 0; i < m_recordCount; i++) {
            const MessageRecord *record = &m_records[i];
            if (record->kind == MessageRecord::KIND_TIMER) {
                m_messages.push_back(TimerMessagePtr(new TimerMessage(record, m_duration)));
            }
        }
        std::sort(m_messages.begin(), m_messages.end(), CompareTimeAscending);
        UpdateNextTime();
    }
}

void TimerMessageManage::UpdateNextTime() {
    if (m_messages.empty()) {
        m_nextTime = MESSAGE_TIME_NONE;
    } else {
        m_nextTime = m_messages.back()->m_triggerTime;
    }
}

} // namespace Mission
