/* Mission::CountMessageManage and Mission::CountMessage (class names from RTTI): the message
 * manager of a count mission and its messages. File name inferred from the classes. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
/* Matching workaround: including vector before the shared pointer places clear after
 * dispose and get_deleter. The reverse order emits clear first. Revisit when the original
 * include order is known. */
#include <vector>
#include "Game/CountMessage.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/MissionManager.h"
#include <algorithm>
#include <cmath>

namespace Mission {

typedef boost::shared_ptr<CountMessage> CountMessagePtr;

CountMessage::CountMessage(const MessageRecord *record, int count) : Message(record) {
    switch (record->mode) {
    case MessageRecord::COUNT_FIXED:
        m_triggerCount = m_record->count;
        break;
    case MessageRecord::COUNT_RATIO:
        m_triggerCount = std::ceil(count * m_record->value);
        break;
    case MessageRecord::COUNT_FROM_END:
        m_triggerCount = count - m_record->count;
        break;
    default:
        m_triggerCount = 0;
        break;
    }
}

CountMessage::~CountMessage() {}

/* The order in which Reset sorts the messages: descending by m_triggerCount (name inferred). */
static bool CompareCountDescending(CountMessagePtr a, CountMessagePtr b) {
    return a->m_triggerCount > b->m_triggerCount;
}

CountMessageManage::CountMessageManage(int id, Type::Id missionType, int maxCount)
    : MessageManage(id, missionType), m_maxCount(maxCount), m_nextCount(MESSAGE_COUNT_NONE) {
    m_messages.reserve(m_recordCount);
    m_savedMessages.reserve(m_recordCount);
    Reset();
}

CountMessageManage::~CountMessageManage() {}

void CountMessageManage::Update(int count) {
    while (m_nextCount != MESSAGE_COUNT_NONE) {
        if (m_nextCount > count) {
            return;
        }
        Type::Id selected = MissionManager::Instance()->m_selected;
        // The copy of the message is destroyed before the message is removed from the list.
        {
            CountMessagePtr message = m_messages.back();
            const MessageRecord *record = message->m_record;
            if (record->targetMissionType == Type::None && m_missionType == selected) {
                message->Show(m_missionType);
            } else if (record->targetMissionType == selected) {
                message->Show(record->targetMissionType);
            }
        }
        m_messages.pop_back();
        UpdateNextCount();
    }
}

/* This and Restore copy each element into a local shared_ptr before push_back: the original calls
 * the copy constructor into a stack temporary and destroys it after push_back. push_back(*it)
 * emits no copy and makes each function 24 bytes shorter. */
void CountMessageManage::Save() {
    m_savedMessages.clear();
    for (std::vector<CountMessagePtr>::iterator it = m_messages.begin(); it != m_messages.end();
         ++it) {
        CountMessagePtr message = *it;
        m_savedMessages.push_back(message);
    }
}

void CountMessageManage::Restore() {
    m_messages.clear();
    for (std::vector<CountMessagePtr>::iterator it = m_savedMessages.begin();
         it != m_savedMessages.end(); ++it) {
        CountMessagePtr message = *it;
        m_messages.push_back(message);
    }
    UpdateNextCount();
}

void CountMessageManage::Reset() {
    m_messages.clear();
    m_savedMessages.clear();
    if (m_records != 0) {
        for (u32 i = 0; i < m_recordCount; i++) {
            const MessageRecord *record = &m_records[i];
            if (record->kind == MessageRecord::KIND_COUNT) {
                m_messages.push_back(CountMessagePtr(new CountMessage(record, m_maxCount)));
            }
        }
        std::sort(m_messages.begin(), m_messages.end(), CompareCountDescending);
        UpdateNextCount();
    }
}

void CountMessageManage::UpdateNextCount() {
    if (m_messages.empty()) {
        m_nextCount = MESSAGE_COUNT_NONE;
    } else {
        m_nextCount = m_messages.back()->m_triggerCount;
    }
}

} // namespace Mission
